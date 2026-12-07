# Plugin panel color balance

The main panels of every plugin except Yinyang use an OKLCH palette. Nian is
the reference at lightness **L ≈ 0.375** and chroma **C ≈ 0.050**. Shun, Kuo,
and Lan match it while keeping their hues. Ren is redder like copper windings;
Zao is lighter and less saturated; Xuan returns to near-black; Qin is more
saturated. The black editor backgrounds and brighter control accents remain
separate from these panel colors.

![Balanced panel color swatches](suite-panel-balance.png)

| Plugin | Main panel | OKLCH L | OKLCH C |
| --- | --- | ---: | ---: |
| Shun De-Esser | `#31425C` | 0.376 | 0.050 |
| Kuo Stereo / Kuo Velvet | `#214A3F` | 0.376 | 0.050 |
| Zao Drive | `#665045` | 0.451 | 0.034 |
| Ren Transformer | `#773737` | 0.422 | 0.090 |
| Xuan Phase | `#14171B` | 0.203 | 0.009 |
| Lan Reverb | `#4C3953` | 0.376 | 0.050 |
| Nian Saturator | `#29445A` | 0.375 | 0.050 |
| Qin Synth | `#69283A` | 0.376 | 0.095 |

The source values live in [`projects/PerceptualPanelPalette.h`](../projects/PerceptualPanelPalette.h).
OKLCH measures the nominal panel fill; bevels and gradients add small local
lightness differences in the rendered editor.
