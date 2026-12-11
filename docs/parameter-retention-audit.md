# Parameter retention audit

All ten plugin test suites passed on 11 December 2026. The shared
`verifyParameterRetention` check covers every registered host parameter,
including frequency controls, switches, modes, and levels.

For each plugin, the check moves controls away from their defaults and verifies:

1. Closing and reopening the editor leaves values unchanged.
2. Preparing the same processor again leaves values unchanged.
3. Switching a supported stereo effect to a mono track layout and back leaves
   values unchanged.
4. Saving and restoring into a new processor works both before and after
   `prepareToPlay`.
5. The complete saved state, including non-parameter metadata, survives a copy.
6. Two copied instances retain every value independently when a frequency
   control (where present) and another control change in one instance.

| Plugin | Result |
| --- | --- |
| Yinyang Compressor | Pass |
| Shun De-Esser | Pass |
| Kuo Stereo | Pass |
| Kuo Velvet | Pass |
| Zao Drive | Pass |
| Ren Transformer | Pass |
| Xuan Phase | Pass |
| Lan Reverb | Pass |
| Nian Saturator | Pass |
| Qin Synth | Pass |

The tests simulate host move and copy behavior through JUCE processor state and
bus layout changes. Logic Pro's actual drag operation requires a macOS host
session and was not run in this Linux environment.
