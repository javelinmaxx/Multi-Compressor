#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include "OversampledTransformer.h"
#include "HighTilt.h"
#include "RatioMapping.h"

namespace character
{
// The order here matches the attack, release, weight, and state arrays below.
enum class Model { fet, vca, variMu, optical };

struct Parameters
{
    // All levels/times use the host control units. mix is normalized to 0..1;
    // sidechainHz == 0 disables the detector high-pass.
    Model model = Model::fet;
    float inputDb = 0, thresholdDb = -18, ratio = 4, attackMs = 10;
    float releaseMs = 150, kneeDb = 6, outputDb = 0, mix = 1;
    float sidechainHz = 80, driveDb = 6, stereoLink = 100, evenHarmonics = 0, highTiltDb = 0;
    float variTransient = 0;
    bool transformer = false, bypass = false, upward = false, midSide = false, autoGain = false;
};

// Reuse parameter-independent curves at the 4x processing rate. Timing bases
// are converted to log coefficients when host parameters change.
struct ControlCurves
{
    static constexpr int expSteps = 4096, logSteps = 2048;
    static constexpr float expMinimum = -12.f, expMaximum = 2.f;
    std::array<float,expSteps+1> exponentials {};
    std::array<float,logSteps+1> logarithms {};
    ControlCurves() noexcept
    {
        for (int i=0;i<=expSteps;++i)
            exponentials[size_t(i)] = std::exp(expMinimum+(expMaximum-expMinimum)*i/expSteps);
        for (int i=0;i<=logSteps;++i)
            logarithms[size_t(i)] = std::log(.5f+.5f*i/logSteps);
    }
    float exp(float x) const noexcept
    {
        if (std::abs(x)<1.e-12f) return 1.f;
        if (!(x>=expMinimum && x<expMaximum)) return std::exp(x);
        const auto position=(x-expMinimum)*(expSteps/(expMaximum-expMinimum));
        const auto index=size_t(position);
        const auto fraction=position-float(index);
        return exponentials[index]+fraction*(exponentials[index+1]-exponentials[index]);
    }
    float log(float x) const noexcept
    {
        if (!(x>=.5f && x<=1.f)) return std::log(x);
        const auto position=(x-.5f)*(2.f*logSteps);
        const auto index=std::min(size_t(position),size_t(logSteps-1));
        const auto fraction=position-float(index);
        return logarithms[index]+fraction*(logarithms[index+1]-logarithms[index]);
    }
};
inline const ControlCurves controlCurves {};

// No allocation, locks, host calls, or GUI dependencies in the processing path.
// Both channels share the same detector and gain to preserve the stereo image.
class Compressor
{
public:
    static constexpr int oversamplingFactor = Oversampling4x::factor;
    static constexpr int latencySamples = Oversampling4x::latencySamples;

    // Convert between the linear signal/envelope domain and the dB control
    // domain. The floor keeps silence and tiny numerical residues finite.
    static float gain (float db) noexcept { return controlCurves.exp (db * 0.11512925465f); }
    static float db (float level) noexcept
    {
        return 20.0f * std::log10 (std::max (level, 1.0e-10f));
    }

    // The fixed -12 dBFS reference is passed through the static transfer
    // curve. Feedback and program-dependent models use the same nominal ratio.
    static float autoMakeupDb (const Parameters& p) noexcept
    {
        if (! p.autoGain) return 0.0f;
        const auto ratio = std::clamp (p.ratio, 1.0f, p.upward ? 2.0f : 40.0f);
        const auto slope = p.upward ? 1.0f - 1.0f / ratio : 1.0f - hostToYangReciprocal (ratio);
        const auto over = -12.0f - p.thresholdDb;
        const auto knee = std::clamp (p.kneeDb, 0.0f, 24.0f);
        return p.upward ? -std::min (12.0f, slope * softKnee (-over, knee))
                        : slope * softKnee (over, knee);
    }

    static float variTransientWeight (float overshootDb) noexcept
    {
        const auto position = std::clamp ((overshootDb - 3.0f) / 3.0f, 0.0f, 1.0f);
        return position * position * (3.0f - 2.0f * position);
    }

    void prepare (double newSampleRate) noexcept
    {
        // Ignore invalid host rates. Prepare filters once here so the audio
        // callback only runs fixed-coefficient, fixed-storage DSP.
        const auto hostRate = std::isfinite (newSampleRate) && newSampleRate >= 8000
                            ? newSampleRate : 44100;
        sampleRate = hostRate * oversamplingFactor;
        for (auto& converter : converters) converter.prepare();
        for (auto& converter : sidechainConverters) converter.prepare();
        smoothing = coefficient (20);
        for (auto& t : transformers)
            t.prepare (sampleRate);
        for (auto& shelf : sidechainShelves)
            shelf.prepare (sampleRate);
        reset();
    }

    void reset() noexcept
    {
        // Clear detector memories, coloration filters, and latency lines when
        // the host starts a new playback or explicitly resets the processor.
        states = {};
        for (auto& converter : converters) converter.reset();
        for (auto& converter : sidechainConverters) converter.reset();
        for (auto& t : transformers)
            t.reset();
        for (auto& shelf : sidechainShelves)
            shelf.reset();
        bypassDelay = {};
        delayPosition = 0;
        hpInput = hpOutput = {};
        meterReduction = 0;
        firstSet = true;
    }

    void setParameters (Parameters p) noexcept
    {
        // Clamp host/state input before it reaches logarithms, time constants,
        // filter coefficients, or nonlinear processing.
        const auto safe = [] (float v, float lo, float hi, float fallback)
        { return std::isfinite (v) ? std::clamp (v, lo, hi) : fallback; };
        p.inputDb = safe (p.inputDb, -24, 24, 0);
        p.thresholdDb = safe (p.thresholdDb, -60, 0, -18);
        p.ratio = safe (p.ratio, 1, 40, 4);
        if (p.upward)
            p.ratio = std::min (p.ratio, 2.0f);
        p.attackMs = safe (p.attackMs, 0.05f, 100, 10);
        p.releaseMs = safe (p.releaseMs, 10, 2000, 150);
        p.kneeDb = safe (p.kneeDb, 0, 24, 6);
        p.outputDb = safe (p.outputDb, -24, 24, 0);
        p.mix = safe (p.mix, 0, 1, 1);
        p.sidechainHz = safe (p.sidechainHz, 0, 300, 80);
        p.driveDb = safe (p.driveDb, 0, 18, 6);
        p.stereoLink = safe (p.stereoLink, 0, 100, 100);
        p.evenHarmonics = safe (p.evenHarmonics, 0, 100, 0);
        p.highTiltDb = safe (p.highTiltDb, 0, 12, 0);
        p.variTransient = safe (p.variTransient, 0, 400, 0);
        const auto nextModel = std::clamp (static_cast<int> (p.model), 0, 3);
        if (! firstSet && nextModel != selected && weights[static_cast<size_t> (nextModel)] <= 0.0f)
        {
            // Wake from the dominant audible detector rather than stale or
            // empty history. Subsequent samples follow the new model's law.
            const auto dominant = static_cast<size_t> (std::max_element (weights.begin(), weights.end()) - weights.begin());
            for (auto& channel : states)
            {
                channel[static_cast<size_t> (nextModel)] = channel[dominant];
                channel[static_cast<size_t> (nextModel)].memory = channel[dominant].reduction;
            }
        }
        selected = nextModel;
        targets = { gain (p.inputDb), p.thresholdDb, p.ratio, p.kneeDb,
                    gain (p.outputDb), p.mix, gain (p.driveDb),
                    p.transformer ? 1.0f : 0.0f, p.bypass ? 1.0f : 0.0f,
                    p.highTiltDb, p.upward ? 1.0f : 0.0f,
                    p.stereoLink * 0.01f, p.midSide ? 1.0f : 0.0f,
                    p.evenHarmonics * 0.01f, p.variTransient * 0.0025f,
                    gain (autoMakeupDb (p)) };
        // This one-pole HPF affects only the detector. High Tilt is a separate
        // shelf applied to the signed sidechain after this HPF.
        hpEnabled = p.sidechainHz > 0;
        hpCoefficient = std::exp (-2 * pi * p.sidechainHz / static_cast<float> (sampleRate));

        // Array order is FET, VCA, variable-mu, optical. Relative to the Attack
        // control they use 0.25x, 1x, 1.5x, and 2x envelope constants. Releases
        // use 0.7x, 1x, 1.6x, and 1x; mu and optical add program-dependent memory.
        attacks = { coefficient (p.attackMs * 0.25f), coefficient (p.attackMs),
                    coefficient (p.attackMs * 1.5f), coefficient (p.attackMs * 2) };
        releases = { coefficient (p.releaseMs * 0.7f), coefficient (p.releaseMs),
                     coefficient (p.releaseMs * 1.6f), coefficient (p.releaseMs) };
        slowRelease = coefficient (p.releaseMs * 6);
        for (size_t m=0;m<attacks.size();++m)
        {
            attackLogs[m]=std::log(attacks[m]);
            releaseLogs[m]=std::log(releases[m]);
        }
        slowReleaseLog=std::log(slowRelease);
        rmsCoefficient = coefficient (10);
        if (firstSet)
        {
            // Start at the selected model/control values rather than ramping
            // from constructor defaults on the first audio block.
            values = targets;
            weights = {};
            weights[static_cast<size_t> (selected)] = 1;
            firstSet = false;
        }
    }

    float reductionDb() const noexcept { return meterReduction; }

    void process (float* const* channels, int channelCount, int frames) noexcept
    { process (channels,channelCount,frames,[] (const auto&, const auto&, int) noexcept {}); }

    template<typename Observer>
    void process (float* const* channels, int channelCount, int frames, Observer&& observe, const float* const* sidechain = nullptr, int sidechainChannels = 0) noexcept
    {
        channelCount = std::clamp (channelCount, 0, 2);
        if (channelCount == 0 || frames <= 0)
            return;
        for (auto& shelf : sidechainShelves)
            shelf.setGainDb (values[highTilt]);
        meterReduction = 0;
        for (int sample = 0; sample < frames; ++sample)
        {
            std::array<Oversampling4x::Frame, 2> highRate {};
            std::array<float, 2> hostInput {};
            for (int ch = 0; ch < channelCount; ++ch)
            {
                const auto c = static_cast<size_t> (ch);
                hostInput[c] = std::isfinite (channels[ch][sample]) ? channels[ch][sample] : 0.0f;
                highRate[c] = converters[c].upsample (hostInput[c]);
            }
            std::array<Oversampling4x::Frame,2> sidechainHigh {};
            if (sidechain != nullptr && sidechainChannels > 0)
                for (int ch = 0; ch < channelCount; ++ch)
                {
                    auto value = sidechain[std::min(ch,sidechainChannels-1)][sample];
                    if (channelCount == 1 && sidechainChannels == 2)
                    {
                        const auto other = sidechain[1][sample];
                        if (std::isfinite(other) && (! std::isfinite(value) || std::abs(other) > std::abs(value))) value = other;
                    }
                    sidechainHigh[static_cast<size_t>(ch)] = sidechainConverters[static_cast<size_t>(ch)].upsample (std::isfinite(value) ? value : 0.f);
                }
            float* highChannels[] { highRate[0].data(), highRate[1].data() };
            const float* detectorChannels[] {sidechainHigh[0].data(),sidechainHigh[1].data()};
            // Detection, control smoothing, compression, M/S, mix, output and
            // transformer share this rate. There is no nested 16x converter.
            processHighRate (highChannels, channelCount, oversamplingFactor, sidechain != nullptr && sidechainChannels > 0 ? detectorChannels : nullptr);
            std::array<float,2> reference {}, processed {};
            for (int ch = 0; ch < channelCount; ++ch)
            {
                const auto c = static_cast<size_t> (ch);
                const auto wet = converters[c].downsample (highRate[c]);
                const auto dry = bypassDelay[c][delayPosition];
                reference[c] = dry;
                bypassDelay[c][delayPosition] = hostInput[c];
                // Keep the full wet engine hot in bypass. Only the original
                // host-rate reference bypasses the anti-aliasing filters.
                channels[ch][sample] = values[bypass] > 0.99999f ? dry
                                    : wet + values[bypass] * (dry - wet);
            }
            for (int ch = 0; ch < channelCount; ++ch) processed[static_cast<size_t> (ch)] = channels[ch][sample];
            observe (reference,processed,channelCount);
            delayPosition = (delayPosition + 1) % static_cast<size_t> (latencySamples);
        }
    }

private:
    void processHighRate (float* const* channels, int channelCount, int frames, const float* const* external) noexcept
    {
        for (int sample = 0; sample < frames; ++sample)
        {
            for (size_t i = 0; i < values.size(); ++i)
            {
                values[i] = targets[i] + smoothing * (values[i] - targets[i]);
                // Float one-poles otherwise stall just short of the target,
                // especially at long time constants and high sample rates.
                if (std::abs (values[i] - targets[i]) < 0.001f * std::max (1.0f, std::abs (targets[i])))
                    values[i] = targets[i];
            }
            for (size_t m = 0; m < weights.size(); ++m)
                weights[m] = (1 - smoothing) * (static_cast<int> (m) == selected ? 1.0f : 0.0f)
                           + smoothing * weights[m];
            // The 20 ms one-pole otherwise never reaches zero. End its tail
            // below -80 dB (about 185 ms) so outgoing detectors can sleep.
            float outgoingWeight = 0;
            for (size_t m = 0; m < weights.size(); ++m)
                if (static_cast<int> (m) != selected) outgoingWeight += weights[m];
            if (outgoingWeight < 0.0001f)
            {
                weights = {};
                weights[static_cast<size_t> (selected)] = 1.0f;
            }

            std::array<float, 2> dry {}, driven {}, sensedDetector {};
            std::array<float, 2> detector {};
            const auto encode = values[midSide] * 0.7071067811865475f;
            for (int ch = 0; ch < channelCount; ++ch)
            {
                const auto c = static_cast<size_t> (ch);
                auto raw = std::isfinite (channels[ch][sample]) ? channels[ch][sample] : 0.0f;
                if (channelCount == 2 && values[midSide] > 0)
                {
                    const auto other = std::isfinite (channels[1 - ch][sample]) ? channels[1 - ch][sample] : 0.0f;
                    // Orthonormal M/S encode: M = (L + R) / sqrt(2), S = (L - R) / sqrt(2).
                    raw = raw * (1.0f - values[midSide])
                        + (ch == 0 ? raw + other : other - raw) * encode;
                }
                dry[c] = raw;
                // Input gain feeds the compressor branch. The untouched input
                // is retained separately for the wet/dry mix and host bypass.
                driven[c] = std::clamp (dry[c] * values[input], -64.0f, 64.0f);
                auto detectorInput = external != nullptr ? external[ch][sample] : dry[c];
                if (external != nullptr && channelCount == 2 && values[midSide] > 0)
                {
                    const auto other = external[1-ch][sample];
                    detectorInput = detectorInput * (1.0f-values[midSide])
                        + (ch == 0 ? detectorInput+other : other-detectorInput)*encode;
                }
                detectorInput = std::clamp (detectorInput * values[input], -64.0f, 64.0f);
                const auto hp = detectorInput - hpInput[c] + hpCoefficient * hpOutput[c];
                hpInput[c] = detectorInput;
                hpOutput[c] = hp;
                const auto sidechain = hpEnabled ? hp : detectorInput;
                // Tilt only the signed detector signal, before rectification
                // and stereo linking. Keep filter history warm when disabled.
                const auto sensed = sidechainShelves[c].process (sidechain);
                // Peak-link the processed left/right detector signals. Every
                // model then sees the same control envelope, preserving stereo.
                sensedDetector[c] = std::abs (sensed);
            }
            const auto linkedPeak = channelCount == 2 ? std::max (sensedDetector[0], sensedDetector[1])
                                                      : sensedDetector[0];
            for (int ch = 0; ch < channelCount; ++ch)
                detector[static_cast<size_t> (ch)] = sensedDetector[static_cast<size_t> (ch)]
                    + values[stereoLink] * (linkedPeak - sensedDetector[static_cast<size_t> (ch)]);

            // Only audible models advance their detectors. Outgoing models
            // remain alive through the fade, then stop until selected again.
            std::array<float, 2> combinedGain {}, reduction {};
            for (int ch = 0; ch < channelCount; ++ch)
            {
                const auto c = static_cast<size_t> (ch);
                // Use the pre-compression sidechain level, including HPF and
                // stereo link, so feedback models share the same overshoot scale.
                const auto transientWeight = values[variTransient] > 0.0f && values[upward] < 0.5f
                    ? variTransientWeight (db (detector[c]) - values[threshold]) : 0.0f;
                for (size_t m = 0; m < states[0].size(); ++m)
                {
                    if (weights[m] <= 0.0f) continue;
                    auto& s = states[c][m];
                    // Feedback senses the previous compressed sidechain sample, before
                    // makeup gain and transformer. This gives a causal one-sample loop.
                    // FET and optical use feed-forward input level. VCA and mu use
                    // their own previous gain-reduced detector value as feedback.
                    const auto feedbackMix = (m == 1 || m == 2)
                        ? (1.0f - values[upward]) * std::clamp (21.0f - values[ratio], 0.0f, 1.0f) : 0.0f;
                    const auto sensed = detector[c] + feedbackMix * (s.feedback - detector[c]);
                    s.energy = rmsCoefficient * s.energy + (1 - rmsCoefficient) * sensed * sensed;
                    // FET/VCA use peak level. Mu/optical use a 10 ms exponential
                    // mean-square detector, converted back to RMS amplitude.
                    const auto level = db ((m == 2 || m == 3) ? std::sqrt (s.energy) : sensed);
                    const auto over = level - values[threshold];
                    const auto hostRatio = std::clamp (values[ratio], 1.0f, 40.0f);
                    float reciprocal = values[upward] > 0.0f
                        ? 1.0f / std::clamp (hostRatio, 1.0f, 2.0f)
                        : hostToYangReciprocal (hostRatio);
                    if (m == 2)
                    {
                        // Mu ratio rises from unity with detector overshoot.
                        const auto activeOver = over * (1 - 2 * values[upward]);
                        const auto rise = 1 - controlCurves.exp (-std::max (activeOver, 0.0f) / 12);
                        if (hostRatio <= 20.0f || values[upward] > 0.0f)
                        {
                            const auto targetRatio = 1.0f / reciprocal;
                            reciprocal = 1.0f / (1.0f + (targetRatio - 1.0f) * rise);
                        }
                        else
                            reciprocal = 1.0f / (1.0f + 19.0f * rise)
                                       + (reciprocal - 0.05f) * rise;
                    }

                    // For detector feedback fraction f, this slope gives an
                    // output slope of 1/R. As R crosses infinity, f reaches
                    // zero so negative ratios remain causal and finite.
                    const auto slope = (1.0f - reciprocal)
                        / std::max (0.001f, 1.0f - feedbackMix * (1.0f - reciprocal));
                    const auto downward = std::clamp (slope * softKnee (over, values[knee]), 0.0f, 80.0f);
                    // Upward compression holds the above-threshold region at unity
                    // gain and raises quieter levels toward threshold with a
                    // below-threshold slope of 1/R. Negative reduction is gain.
                    const auto upwardSlope = 1 - reciprocal;
                    const auto upwardGain = std::max (-12.0f, -upwardSlope * softKnee (-over, values[knee]));
                    const auto desired = downward * (1 - values[upward]) + upwardGain * values[upward];
                    auto attack = attacks[m];
                    // Keep the discrete feedback loop stable at high ratios / low rates.
                    if (m == 1 || m == 2)
                        // Bound the feedback attack coefficient for stability at
                        // high ratios, where a one-sample loop can otherwise ring.
                        attack = std::max (attack, 1 - 0.5f / (1 + std::abs (slope) * feedbackMix));
                    // Mu recovery gets slower as stored gain reduction deepens.
                    auto releaseExponent = m == 2 ? releaseLogs[m]/(1 + std::abs (s.reduction) * 0.06f)
                                                  : releaseLogs[m];
                    // VariTransient ramps between 3 and 6 dB of detector overshoot.
                    // At 400%, attack reaches 4x and release reaches 1/4x.
                    const auto transientFactor = 1.0f + 3.0f * values[variTransient] * transientWeight;
                    if (transientFactor > 1.0f)
                    {
                        attack = controlCurves.exp ((m == 1 || m == 2 ? controlCurves.log(attack) : attackLogs[m]) / transientFactor);
                        releaseExponent *= transientFactor;
                    }
                    const auto release = m != 2 && transientFactor <= 1.0f
                        ? releases[m] : controlCurves.exp (releaseExponent);
                    // In upward mode the control state goes negative as gain rises,
                    // so attack/release must compare gain magnitude, not sign.
                    const auto a = std::abs (desired) > std::abs (s.reduction) ? attack : release;
                    s.reduction = desired + a * (s.reduction - desired);
                    auto gr = s.reduction;
                    if (m == 3)
                    {
                        // Optical combines its main envelope with a slower memory:
                        // the latter recovers at six times the Release setting.
                        const auto slowAttack = transientFactor > 1.0f
                            ? controlCurves.exp (attackLogs[m] / transientFactor) : attacks[m];
                        const auto slowRecovery = transientFactor > 1.0f
                            ? controlCurves.exp (slowReleaseLog * transientFactor) : slowRelease;
                        const auto slow = std::abs (desired) > std::abs (s.memory) ? slowAttack : slowRecovery;
                        s.memory = desired + slow * (s.memory - desired);
                        gr = 0.65f * gr + 0.35f * s.memory;
                    }
                    const auto g = gain (-gr);
                    // Store this model's previous compressed detector level for
                    // the next feedback-model sample. Makeup gain is not in the loop.
                    s.feedback = detector[c] * g;
                    combinedGain[c] += weights[m] * g;
                    reduction[c] += weights[m] * gr;
                }
            }
            for (int ch = 0; ch < channelCount; ++ch)
                meterReduction = std::max (meterReduction, std::abs (reduction[static_cast<size_t> (ch)]) * (1 - values[bypass]));

            for (int ch = 0; ch < channelCount; ++ch)
            {
                const auto c = static_cast<size_t> (ch);
                // Mix the compressed/input-gained path with the original input,
                // then apply output gain. Transformer coloration follows both.
                const auto mixed = (dry[c] + values[mix] * (driven[c] * combinedGain[c] * values[autoMakeup] - dry[c]))
                                 * values[output];
                // The transformer core already receives 4x samples. Off skips
                // its nonlinear equations; the shared converter stays active.
                const auto transformerEnabled = targets[transformer] > 0.5f;
                const auto coloured = transformerEnabled
                    ? transformers[c].process (mixed, values[drive], values[evenHarmonics])
                    : 0.0f;
                // Blend transformer coloration independently, after the mix
                // and output gain. High Tilt changes detector sensitivity only.
                channels[ch][sample] = transformerEnabled
                    ? mixed + values[transformer] * (coloured - mixed)
                    : mixed;
            }
            if (channelCount == 2 && values[midSide] > 0)
            {
                // Reverse M/S matrix restores L/R after compression and output processing.
                const auto left = channels[0][sample], right = channels[1][sample];
                const auto decodedLeft = (left + right) * 0.7071067811865475f;
                const auto decodedRight = (left - right) * 0.7071067811865475f;
                channels[0][sample] = left * (1.0f - values[midSide]) + decodedLeft * values[midSide];
                channels[1][sample] = right * (1.0f - values[midSide]) + decodedRight * values[midSide];
            }
        }
    }

private:
    friend struct CompressorTestAccess;
    static constexpr float pi = 3.14159265358979323846f;
    // Indexes into the smoothed value/target arrays above.
    enum Control { input, threshold, ratio, knee, output, mix, drive, transformer, bypass, highTilt, upward, stereoLink, midSide, evenHarmonics, variTransient, autoMakeup };

    struct Detector
    {
        float reduction = 0; // Main envelope, in dB of gain reduction.
        float energy = 0;    // Mean-square level used by the RMS detector models.
        float feedback = 0;  // Previous gain-reduced sidechain amplitude.
        float memory = 0;    // Optical model's slower recovery envelope, in dB.
    };

    float coefficient (float ms) const noexcept
    {
        // One-pole time coefficient: exp(-1 / (time in seconds * sample rate)).
        return std::exp (-1.0f / (std::max (ms, 0.02f) * 0.001f * static_cast<float> (sampleRate)));
    }

    static float softKnee (float over, float width) noexcept
    {
        // Continuous quadratic knee: zero below -K/2, linear above +K/2,
        // with a parabola joining the two regions. width is in dB.
        if (width < 0.001f)
            return std::max (over, 0.0f);
        if (over <= -width * 0.5f) return 0;
        if (over >= width * 0.5f) return over;
        const auto x = over + width * 0.5f;
        return x * x / (2 * width);
    }

    double sampleRate = 44100;
    bool firstSet = true, hpEnabled = true;
    int selected = 0;
    float smoothing = 0, hpCoefficient = 0, slowRelease = 0, rmsCoefficient = 0;
    float slowReleaseLog = 0;
    float meterReduction = 0;
    std::array<float, 16> values {}, targets {};
    std::array<float, 4> weights {}, attacks {}, releases {};
    std::array<float, 4> attackLogs {}, releaseLogs {};
    std::array<std::array<Detector, 4>, 2> states {};
    std::array<Oversampling4x, 2> converters {}, sidechainConverters {};
    std::array<TransformerCore, 2> transformers {};
    std::array<HighTilt, 2> sidechainShelves {};
    std::array<std::array<float, latencySamples>, 2> bypassDelay {};
    size_t delayPosition = 0;
    std::array<float, 2> hpInput {}, hpOutput {};
};
} // namespace character
