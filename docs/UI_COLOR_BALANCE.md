# Plugin panel color balance

The main panels of every plugin except Yinyang use a shared perceptual target.
Colors are converted from sRGB to OKLCH; panel lightness **L ≈ 0.375** and
chroma **C ≈ 0.050** give comparable visual weight while each plugin keeps its
own hue. Xuan retains a neutral black/gray character with **C ≈ 0.009**. The
black editor backgrounds and brighter control accents remain separate from
this panel target.

![Balanced panel color swatches](suite-panel-balance.png)

| Plugin | Main panel | OKLCH L | OKLCH C |
| --- | --- | ---: | ---: |
| Shun De-Esser | `#31425C` | 0.376 | 0.050 |
| Kuo Stereo / Kuo Velvet | `#214A3F` | 0.376 | 0.050 |
| Zao Drive | `#57392A` | 0.376 | 0.049 |
| Ren Transformer | `#58363A` | 0.375 | 0.049 |
| Xuan Phase | `#3E4146` | 0.374 | 0.009 |
| Lan Reverb | `#4C3953` | 0.376 | 0.050 |
| Nian Saturator | `#29445A` | 0.375 | 0.050 |
| Qin Synth | `#58363D` | 0.376 | 0.050 |

The source values live in [`projects/PerceptualPanelPalette.h`](../projects/PerceptualPanelPalette.h).
OKLCH measures the nominal panel fill; bevels and gradients add small local
lightness differences in the rendered editor.
