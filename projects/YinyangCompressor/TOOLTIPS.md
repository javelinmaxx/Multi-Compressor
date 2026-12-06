# Yinyang Compressor hover hints

![Yinyang Compressor with the Output transformer hint visible](Previews/yinyang-tooltip.png)

| Control | Hover hint |
| --- | --- |
| Plugin title | Developer: J-Sonic Team; Year: 2026; Version: 0.8.0 |
| Compressor model | Selects the compressor model used for detection and gain reduction. |
| Output transformer | Saves CPU when Off; adds transformer color when On. |
| Bypass | Bypasses compression and coloration for a direct comparison. |
| Yin/Yang mode | Switches between Yang compression above threshold and Yin boosting below threshold. |
| Mid/Side mode | Processes stereo as mid and side before decoding it back to left and right. |
| Input | Adjusts the level entering the compressor and its detector. |
| Threshold | Sets the level above which Yang compresses and below which Yin boosts. |
| Ratio | Sets Yang compression from 1:1 through infinity to negative ratios, or Yin compression up to 2:1. |
| Attack | Sets attack timing in Yang and release timing in Yin. |
| Release | Sets release timing in Yang and attack timing in Yin. |
| Knee | Softens the transition around the compression threshold. |
| Output | Adjusts output gain after the wet and dry mix. |
| Auto Gain | Matches the expected level at minus twelve dBFS from Threshold and Ratio while leaving Output as a manual trim. |
| Mix | Blends the processed signal with the original input. |
| Detector HPF | Removes low frequencies from the detector, with 0 Hz disabling the filter. |
| Core drive | Increases saturation in the enabled output transformer. |
| Stereo link | Blends each channel's detector toward the louder channel's detector. |
| DC bias | Adds transformer asymmetry to increase even harmonics. |
| VariTransient | Slows attack and speeds release when the detector is three to six decibels above Threshold. |
| SC High Tilt | Boosts high frequencies in the sidechain to increase their compression sensitivity. |
| History display | Click to show or hide translucent input and output waveforms on a zero to minus forty-eight dBFS scale behind the gain history. |
