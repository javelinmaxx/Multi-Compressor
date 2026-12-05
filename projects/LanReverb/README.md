# Lan Reverb

A stereo reverb/delay for long, wide tails and high wet mixes, with automatic
feedback resonance control. Version **0.8.0**, by **J-Sonic Team**, **2026**.

![Native editor](Previews/lan-reverb.png)

## Controls

| Control | Range / default | Function |
|---|---|---|
| Time | 20–500 ms / 90 ms; note lengths with Sync | Repeat time at zero Scatter; reference room size at full Scatter |
| Sync | Off | Switches Time between milliseconds and DAW-synchronized note lengths |
| Decay | 0.3–40 s / 10 s | Nominal RT60, with further loss from damping, interpolation and automatic EQ |
| Pre-delay | 0–200 ms / 20 ms | Delay before the wet network; dry remains immediate |
| Scatter | 0–100% / 100% | Morphs regular stereo delay into a dense stereo reverb |
| Diffusion | 0–100% / 85% | Fine mixing density and independent per-tap feedback gain motion up to ±3 dB |
| Width | 0–200% / 125% | Normalized wet mid/side balance; zero is mono |
| Tap Shift | −100–100% / 0% | Offsets feedback read positions by different amounts per line |
| Phase | 0–100% / 60% | All-pass phase dispersion and automatic phase/tap steering |
| Tame | 0–100% / 75% | Strength of narrow automatic feedback EQ, sharing a 6 dB total cut budget |
| Wet Tame | 0–100% / Off | Cuts wet-output peaks above a level-matched pink spectrum shaped by the wet EQ, up to 3 dB per band |
| Shimmer | 0–100% / Off | Adds a +12-semitone, 2× oversampled layer to the source feeding the delay network |
| Feedback shelf handles | 20–20,000 Hz; −12–+3 dB / 0 dB | Drag the gold L/H nodes to shape the feedback; positive gain is capped by the loop headroom |
| Wet shelf handles | 20–20,000 Hz; −12–+6 dB / 0 dB | Drag the cyan L/H nodes to shape only the wet output |
| Dry / Wet | 0–100% / 80% | Linear mix, including true full-wet operation for sends |
| Output | −24–12 dB / 0 dB | Final output gain |
| Auto | On | Enables input-aware spectral peak analysis and automatic correction |
| Bypass | Off | Returns immediate dry audio while keeping the tail and analysis hot |

The ebony-and-gold editor matches the collection, scales from 50% to 120%, and
provides one-sentence control hints. Hover over its title for developer, year,
and version. The plot compares input and feedback power spectra, plus the wet spectrum when Wet Tame is active; gold markers
indicate tracked feedback resonances and cyan markers indicate wet tame bands. The drawn spectra use light smoothing across
neighboring log-frequency bins and between display frames to avoid jagged,
flickering traces; the analyser and feedback processing use their original data.
The input and feedback spectra keep updating while the editor is open, even
with Auto, Tame, and Phase off. In that state the worker computes only the
spectra and wet tame if enabled; feedback resonance detection and correction stay off. Closing the editor also
stops spectrum capture when Auto and Wet Tame are off.
A pale target EQ curve combines the narrow feedback tamer filters with the capped feedback shelves; a cyan curve overlays the wet-output EQ. The reduction readout shows the deepest
requested EQ cut, not a broadband gain-reduction meter.

The tap display below the controls shows all eight wet pickups (cyan) and
feedback read taps (gold) over the first three seconds. Gold tracks show the
active crossfade movement and a faint outline marks a queued destination.
Repeat stems use the current feedback gain to estimate each tap's level on a
−60 to 0 dB scale; each row also prints its current loop gain. These are
nominal amplitudes, since mixing, EQ and limiting alter real tail levels.

## Tempo-synchronized Time

Enable **Sync** beside the Time label to select musical note lengths with the
same knob: 1/64 through 1/1, including triplet (**T**) and dotted (**D**) values.
The choices increase in duration around the knob; the default synced value is
1/8. With Sync off, Time returns to its stored 20–500 ms value. The free time,
note selection and Sync state are separately automated and saved in sessions.

The processor reads the DAW's tempo each callback, including while transport is
stopped. A quarter note is 500 ms at 120 BPM, a dotted quarter 750 ms, and a
quarter-note triplet about 333.33 ms. Delay times follow host tempo changes
through the existing queued 250 ms tap crossfades; this follows tempo, rather
than resetting the echo phase to the bar on playback. Scatter 0% gives regular
note-timed repeats, while higher Scatter uses the selected note as the reference
for its spread delay lengths. Pre-delay remains an independent millisecond value.

Supported host tempo is 20–400 BPM; missing, invalid or unsupported data retains
the last valid value, initially 120 BPM in standalone or without host tempo.
The longest choice is a dotted whole note (18 s at 20 BPM). Delay buffers are
reserved during prepare so tempo automation never allocates memory on the audio
thread. This increases reserved delay memory to roughly 42 MB at 48 kHz and
scales with sample rate, independent of the current Time setting. Host latency
remains zero; the reported tail is 120 s with neutral/cut shelves and potentially
infinite with either feedback shelf boosted because diffusion can momentarily raise loop gain.

## Delay to reverb with Scatter

**Scatter 0%** aligns all delay lines to Time, disables inter-line mixing and
phase spreading, and reads them through input-aligned stereo pickups. This gives
regular, independent left/right delay repeats rather than eight unrelated echoes.
Pre-delay still offsets the first repeat; Tap Shift moves their common feedback
delay, and automatic EQ can still tame ringing. Phase and Diffusion introduce no
spreading at this endpoint. Mono input stays mono before intentional Width changes.

As Scatter rises, delay lengths separate, phase spreading enters the loop, and
the output pickups rotate toward the stereo reverb field. **Scatter 100%** uses
the full spread and phase network. Diffusion fine-tunes feedback mixing from 25%
to 100% of the full rotation at that endpoint, so its minimum does not disable
the reverb. Scatter defaults to 100% and is smoothed over 50 ms; tap changes keep
their queued 250 ms crossfades. Intermediate settings may have additional decay
loss from the phase-path blend, so Decay remains a nominal control.

Diffusion also sets the depth of independent random feedback-gain targets for
each tap, from no level variation at zero to ±3 dB at full Scatter and
Diffusion. The gain motion follows Scatter so its zero endpoint keeps the
independent stereo delay channels intact. Targets are sampled
every half-Time interval and glide smoothly across the same interval, including
when Time is synchronized to the DAW. This variation acts on recirculated
feedback, leaving the first wet pickup and dry path untouched.

## Signal path

`input → wet pre-delay → original + Shimmer octave layer → input injection → delay-line writes`

`delay-line wet taps → stereo pickups → Width → wet shelf EQ → wet tame → dry/wet mix → Output`

`separate feedback taps → narrow feedback tamer EQ → capped shelves → phase dispersion → damping → orthogonal mixing → capped feedback gains → linked soft limiter → delay-line writes`

The wet return is read **before** feedback EQ, phase processing and loop damping. Those
stages process only the recirculated signal, which is added to the independent
input injection at the next delay-line write. The separate wet EQ and wet tame
process only the wet output after Width; neither affects the feedback or dry signal. Manual Tap Shift and
automatic phase-guided tap steering move the feedback read heads only; the wet
read heads retain the Time/Scatter spacing. Automatic feedback gain adjustments
also do not change the source injection gain.

Two different projections of the network form the wet stereo output. Width is
applied **outside** the feedback loop, then mixed with the immediate dry path.
Stereo input is retained, and matched mono input/output is also supported.

Three stages of Givens rotations mix the feedback lines orthogonally at every
Diffusion setting. This avoids the loss of tail energy caused by interpolating
between identity and a fixed matrix. Per-line gains use
`min(0.9995, 10^(−3 × nominal_loop_seconds / Decay))`, including the Scatter-scaled feedback phase-delay
buffer length. This describes a nominal RT60, not an exact broadband decay:
18 Hz DC/bass damping, a high-frequency low-pass, fractional delay interpolation,
EQ, and time variation change the measured result.

The phase branch now has **sixteen independently tracked automatic all-pass
sections per feedback line**, so all sixteen detected resonance bands can guide
phase correction simultaneously. Frequency, detected width and resonance
strength determine each section's target, and the Phase knob scales its depth.
Sections retain their identities when the detector changes band priority.
The existing manual diffuser remains ahead of these sections.

Phase processing is deliberately subtle: the combined delay budget is **5 ms**,
allocated as 1 ms maximum group delay for the manual diffuser, 0.1875 ms for each
of the sixteen automatic sections, and at most ±1 ms of automatic feedback-tap
steering. This is independent of the intentional Time, Pre-delay and manual
Tap Shift settings. Automatic tap offsets no longer grow with long synchronized
notes. The manual diffuser's underlying delays are now approximately
0.25–0.775 ms. Its coefficient limit bounds its worst-case group delay.
At low sample rates each automatic section reserves at least 2.1 samples;
the manual diffuser and automatic tap share the remaining budget equally
(up to 1 ms each), keeping the combined limit at 5 ms even at 8 kHz.

Each automatic section is a second-order all-pass implemented with two
normalized scattering junctions. The pole radius and center are constrained
throughout parameter ramps so each section's frozen group delay stays within
its per-section budget. Frequency focus is broadened where necessary to respect that
limit; these are not arbitrary narrow filters with unlimited group delay.
The fixed response has unity magnitude. Normalized junctions preserve joint
signal/state energy during modulation, avoiding feedback gain from changing
biquad coefficients. Alternating lines use different modest phase targets.
The target excursion is at most 22.5° or 45° beyond a two-sample baseline before
strength scaling and delay constraints; it is not a guarantee of that exact
angle after constraints or after combining bands.

**Phase coefficient changes ramp over 250 ms**, including release when Auto
or Phase turns off. Inactive automatic sections settle to two-sample pure
delays rather than retaining high-Q poles; the sixteen sections' 32 samples are
included in the nominal loop-time gain calculation. Phase 0 retains this short
baseline and the manual diffuser's pure delay. Scatter 0 bypasses the complete
phase branch. Dry and first wet arrivals still bypass all phase correction.

The 5 ms bound describes the phase branch and automatic tap offsets, not the
whole reverb delay or EQ/damping group delay. Intermediate Scatter settings and
tap crossfades combine paths and can introduce combing; they are not a guarantee
of a flat magnitude or uniformly bounded composite group delay during morphing.
These operations alter feedback reinforcement; EQ supplies explicit attenuation,
and automatic phase processing does not yet measure whether each new target
improves the resulting tail.

**Tap changes take 250 ms** through a convex quintic crossfade between old and new
read positions, with later requests queued until the current fade finishes.
Pre-delay uses the same transition. This avoids abrupt read-head jumps and
continuous Doppler sweeps, although changing a populated delay network can still
produce audible coloration or modulation.

## Draggable feedback shelves

Drag the **L** and **H** handles on the spectrum horizontally to choose each
shelf's transition frequency and vertically to set its gain. Double-click a
handle to restore its default frequency and 0 dB. Both axes support host
automation and session recall, and remain usable at 50%–120% UI scaling.
Both shelves independently cover 20 Hz–20 kHz with continuous frequency values,
and their transition frequencies can cross freely. At low sample rates,
the display and DSP cap the frequency at 98% of Nyquist.
The curve shows the capped feedback EQ response, excluding level-dependent limiting;
the feedback filter banks follow it
through their existing 20 ms warm-up and 250 ms crossfade.

Shelves process **feedback only**, including when Auto is off. They do not
filter the dry signal or the first wet arrivals. Both shelves range from
−12 dB to +3 dB, with the same limits for dragging and host automation.
Positive shelf gain is limited by the nominal loop gain headroom, including the
combined boost of both shelves. The loop remains at or below unity with
Diffusion's tap-level motion excluded from this calculation; its ±3 dB movement
can briefly push loop gain above unity. A linked soft limiter bounds returning
feedback. Auto/Tame remain available for feedback resonance control.

The cyan L/H handles control separate wet-output shelves from −12 to +6 dB.
They do not change the feedback loop or dry path. **Wet Tame** compares the
measured pre-tame wet spectrum with a level-matched pink spectrum multiplied by
the wet EQ response. It selects up to eight separated excess peaks and applies
attenuation only, capped at **3 dB per band** before Wet Tame scaling. Each wet
filter changes smoothly through a short bank crossfade. Wet Tame off skips its
analysis and filtering; the wet shelves still work.

## Shimmer input layer

**Shimmer** feeds the incoming wet source into a +12-semitone granular delay shifter
running at **2× the host sample rate**, with FIR anti-imaging and anti-aliasing
filters around the pitch shifter. The knob adds 0–100% of that octave-up signal
to the original source at the feedback-network injection. The original source
is retained at its existing level. The recirculating feedback is not repeatedly
pitch shifted, so this is one added octave rather than a recursively rising
pitch staircase. Shimmer follows wet Pre-delay, then adds its own grain timing.

Four 200 ms delay grains overlap at 50 ms intervals, with shared timing for
both channels. Each read head advances at twice the input speed. Concentrated Hann windows
(Hann raised to the eighth power, normalized across all four heads)
fade the head resets smoothly and sum to unity, preventing periodic level dips
on a constant signal. Window coefficients and delay memory are prepared in
advance; the pitch path performs no FFT or per-sample trigonometric operations.

The added layer spreads onsets over up to approximately 200 ms plus FIR timing,
while the dry path reports zero latency. Fixed-duration grains can introduce
modulation sidebands and small tuning offsets on sustained off-grid notes;
this is a diffuse shimmer texture. The test report measures these offsets and
provides comparison audio. Source protection and the grey input spectrum
include the generated layer to protect it from unintended resonance correction.

The arriving pitched signal fades in over **100 ms** with a smooth S curve.
The fade starts when the delayed layer becomes audible (above −80 dBFS),
and re-arms after 50 ms below that level; both channels share the same gain.
This also softens new phrases while Shimmer stays enabled. The send control
still changes over 250 ms. At Off, both the grain shifter and its FIR
converter stop to save CPU; reenabling clears stale pitch buffers. Host or
plugin bypass keeps an enabled Shimmer running with the rest of the network.
Adding the octave can raise wet levels, so Output remains available for gain
adjustment. No automatic output normalization is applied.

## Automatic resonance control

A background worker transforms a 4,096-sample Hann-windowed frame at up to
10 updates/s. It sums channel powers rather than cancelling anti-phase stereo.
Input peaks are protected before feedback candidates are scored. A robust
neighboring-bin median preserves quieter notes beside loud partials; peaks
within 60 dB of the strongest input bin and above the absolute noise floor are
eligible. Strong peaks receive an absolute guard of 4% of (Decay + 1.25 s),
clamped to **250–650 ms** after they leave the input; weaker 6–12 dB peaks use
200 ms. Protection covers neighboring bins and revokes overlapping held cuts
when a new note arrives.

After this short guard, remembered source identity becomes conditional rather
than a blanket veto. The worker fits **dB-per-second decay slopes** across eight
frames (normally 0.7 s), requiring at least six frames. Each peak's three-bin
power is compared with the median decay of at least three populated bands from
a 24-band logarithmic reference spectrum, excluding the candidate's band and
its immediate neighbors. The reference must decay
faster than 0.6 dB/s, and the candidate must decay at least 35% more slowly, with
an additional advantage above max(0.6 dB/s, 20% of the reference rate). Clearly
rising peaks are excluded from this relative-decay evidence. Equal-rate tails,
regardless of their original spectral levels, and single tones with no usable
reference do not supply evidence to override source memory. The remembered
identity expires after Decay + 1.25 s; source notes still present in the input
remain guarded. A stream gap above 300 ms clears slope history.

Up to sixteen separated bands receive attenuation-only cuts capped at **6 dB**
before Tame scaling (4.5 dB for one band at the default 75%). The stages share
a 6 dB total attenuation budget: if their requested cuts sum above that value,
they are scaled together. This guarantees a static combined tamer response no
deeper than −6 dB, even if bands overlap; shelf cuts are separate from this limit. Without comparative decay
evidence, a feedback peak must exceed its neighborhood by 8 dB beyond input
prominence and persist for about 300 ms. Strong slow-decay evidence lowers this
to 6 dB and about 200 ms, raises priority and increases the requested cut within the same 6 dB cap.
The EQ bandwidth is half the detector's tracked width, with Q up to 28 rather
than 14. The source-protection/detection widths remain unchanged. Filtering
is still limited by the accuracy of the FFT-derived center frequencies. This is not a
continuous-frequency detector. Held notches release with a **1.2 s** time
constant, reducing the influence of old decisions.

Two fixed filter banks warm for 20 ms and crossfade over 250 ms, preventing
coefficient jumps. The callback neither runs FFTs nor waits for the worker; it
uses a bounded single job slot and lock-free atomic result publication. Missed
jobs are dropped rather than queued without bound. Auto Off stops feedback-correction analysis when Wet Tame and the spectrum monitor are also off; so does Tame at zero when Phase is zero
or Scatter is zero. Wet Tame can run independently. Phase still supplies its static
manual dispersion when Auto is off and Scatter is above zero.

Protection favors preserving observed musical content while a note is present
or within its short guard; later, measured slow decay can identify ringing at
the same frequency. Sparse or ambiguous tails retain source protection. Source history is
retained across Auto toggles and aged by stream time; preparing a new stream
clears it. Source peaks must have been observed while analysis was enabled.

A **linked feedback soft limiter** now controls growth without forcing every
tail to fade. It measures the instantaneous vector norm of all eight returning
feedback lines after their decay gains, then applies one shared gain. Below a
combined norm of 0.5, it is exactly unity. Above that knee it smoothly approaches
a norm of 1: `r_out = 0.5 + 0.5 × tanh(2 × r_in − 1)`. Relative line balance is
preserved, with no independent channel clipping or attack/release overshoot.

There is no fixed gain reduction or leakage in this limiter. Diffusion gain
motion can briefly offset the loop's losses, and feedback may settle at a bounded
sustained level rather than exploding. Not every setting will sustain,
and the tail can evolve or settle into resonant modes. The limiter does not
freeze the existing waveform or guarantee a spectrally unchanged infinite tail.

The limiter sits **before fresh source injection** and outside the wet output.
It therefore preserves incoming transients and first wet arrivals; the dry path
is unchanged. This is a feedback-stability control, not a final output ceiling:
fresh input, stereo pickup summation and Output gain can still produce peaks
above 0 dBFS. Nonfinite input samples and delay writes remain contained.

The feedback loop can sustain indefinitely, including when a feedback shelf is
boosted. The host-facing tail property stays at a finite **120 s** because the
Audio Unit validator reads it during plug-in validation. This property does not
stop the audio feedback after 120 s.

## Build and verify

```sh
cmake -S projects/LanReverb -B build/lan -DCMAKE_BUILD_TYPE=Release -DLAN_REVERB_BUILD_TESTS=ON
cmake --build build/lan --target LanReverb_VST3 LanReverb_Standalone LanReverbTests --parallel 3
./build/lan/LanReverbTests --report /tmp/lan-reverb-report
python3 projects/LanReverb/Tests/generate_report.py /tmp/lan-reverb-report --publish
```

On Linux, run GUI-linked tests under `xvfb-run -a` if there is no display. For a
native preview, use `LanReverbTests --editor /tmp/lan-reverb.png`; the repository's
`projects/ZaoDrive/Tests/with_x11_atoms.py` helper seeds window-manager atoms for
minimal Xvfb environments. Plot generation needs Python `numpy` and `matplotlib`.

macOS also provides `LanReverb_AU`; the root `build-macos-all.sh` discovers this
project automatically. Validate the installed AU with `auval -v aufx LnR1 Chra`.
Windows workflows are unchanged. The latency reported to
the host is **zero samples**; wet pre-delay and feedback delay remain intentional
effect timing. The host tail report is finite at 120 s for all shelf settings.

See the [test report](Tests/Reports/README.md) for reproducible measurements and
scope, and [TOOLTIPS.md](TOOLTIPS.md) for the complete hover text.
