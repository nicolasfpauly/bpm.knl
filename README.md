# Tempo Listen · bpm.knl

Live tempo estimates for the original OP-1 · HK 3.4 beta 27 · 0.2.0 experimental

[Download bpm.knl](https://github.com/nicolasfpauly/bpm.knl/raw/refs/heads/main/dist/bpm.knl) · [Checksum](SHA256SUMS)

## Listen

Open **Tempo**. Hold blue for 4–12 seconds over a steady beat. Release to read the tempo.

| Gesture | Action |
| --- | --- |
| Hold blue | Start or repeat analysis |
| Release blue | Finish the estimate |
| Turn white | Choose half, original or double tempo within 40–220 BPM |
| Click green | Apply the candidate to the current Tape |
| Click orange | Cancel without changing tempo |

Use a steady input. Green changes Tape tempo without stretching audio. External clock blocks changes.

Install with Qennel. Hardware testing pending.

## Build

Use the HK beta 27 source and Blackfin toolchain. Set KENNEL to the absolute path of ext/kennel and TC to the toolchain directory containing bin/bfin-elf-gcc. Set PYTHON if needed.

```sh
sh tests/run.sh
sh build.sh
python3 verify.py
shasum -a 256 dist/bpm.knl
```

GPL-3.0-or-later with OP-1 firmware permission. See [LICENSE](LICENSE) and [NOTICE](NOTICE).
