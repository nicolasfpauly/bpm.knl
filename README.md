# Tempo Listen · bpm.knl

An experimental tempo detector for the **original OP-1** running standard Hundekraft 3.4 beta 27. Version 0.2.0 adds live listening to the standalone BPM analyser. No Library or Clip Editor dependency.

[Download bpm.knl](https://github.com/nicolasfpauly/bpm.knl/raw/refs/heads/main/dist/bpm.knl) · [Checksum](SHA256SUMS)

## Listen

Select your input on the OP-1 and open **Tempo**. Hold the **blue encoder** over a steady rhythm for 4–12 seconds. Release it to freeze the estimate. The progress line covers 12 seconds. Three short bars indicate how consistently the onsets support the estimate. They are a heuristic, not a probability.

| Gesture | Action |
| --- | --- |
| Hold blue | Start or repeat analysis |
| Release blue | Finish the estimate |
| Turn white | Choose half, original or double tempo within 40–220 BPM |
| Click green | Apply the candidate to the current Tape |
| Click orange | Cancel without changing tempo |

Shift combinations are left to the firmware and Line Clock. External MIDI clock modes block Apply. A successful Apply changes the tempo stored with the tape. It neither stretches existing recordings nor aligns playback phase.

## Inputs and limits

The plugin receives the selected mono input provided by HK (mic, line, radio or USB audio, subject to routing). It never switches sources, records a file, rewrites samples or mutes the monitor. The read-only input observer is attached for the listening session. A full observer chain reports INPUT BUSY. Change source between attempts. A source change during listening invalidates the take.

The detector votes over onset intervals from 60 to 190 BPM. Syncopation, weak transients, other input processors, rubato and half/double time can mislead it. Try a clear drum passage. NO STEADY BEAT leaves the tempo alone.

The existing bpm.analysis v1 interface remains available for clients. The background scanner still analyses recent Tape recordings after the transport stops and keeps eight results. Live analysis takes priority. Both analysis workspaces use the heap and are released when finished. The plugin code and cache stay resident.

## Install and test

Keep a backup of any previous bpm.knl. Import dist/bpm.knl in Qennel, confirm the single plugin, then press T1 on the OP-1 when prompted. Check that BPM is loaded after restart. This build has passed host tests and SDK relocation checks. Hardware validation is pending.

Try a metronome at 120 BPM on line-in. Check for 120, turn white to 60 and cancel. Confirm that the previous project tempo is unchanged. Repeat and apply 120 with green. Try silence, exit Tempo while listening, and check Shift controls with Line Clock installed.

## Build

Use the HK beta 27 source and Blackfin toolchain. Set KENNEL to the absolute path of ext/kennel and TC to the toolchain directory containing bin/bfin-elf-gcc. Set PYTHON if needed.

```sh
sh tests/run.sh
sh build.sh
python3 verify.py
shasum -a 256 dist/bpm.knl
```

Host tests use Clang with ASan and UBSan. They exercise synthetic pulse trains, silence, both sample rates, confidence, half and double choices, cancellation, external clock, memory and observer errors, and the legacy interface. Build verification checks the plugin header, imports and relocation against the selected SDK.

GPL-3.0-or-later with OP-1 firmware permission. See [LICENSE](LICENSE) and [NOTICE](NOTICE).
