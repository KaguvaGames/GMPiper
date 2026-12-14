# Testing

The demo tests itself: start it with the environment variable `GMPIPER_AUTOTEST=1`, or with `autotest` as an argument. It
runs about 300 checks, then the three demo pages, writes `gmpiper_autotest_log.txt` and three screenshots into its save
folder, and closes. The last line is `done RESULT=PASS` or `done RESULT=FAIL`.

It needs the five demo voices and ONNX Runtime:

```powershell
python tools/fetch_voices.py
python tools/fetch_onnxruntime.py
```

What it checks, with fixed texts and fixed seeds:

| Group | Checks |
|---|---|
| Text | sentences, numbers, money, times, abbreviations, Spanish stress and accents, own words, against phonemes written by hand |
| Voices | five voices load side by side; files that are missing or damaged; voices from a buffer; speaker names |
| Speech, for each voice | length within 3% of the known one, loudness, peaks below full scale, no silent holes inside a sentence, no clicks where two pieces join |
| Streaming | pieces follow each other without gaps or overlaps, exactly one end event, nothing after it |
| Timings | phonemes and words are in order, inside the audio, and there is sound where a word is said; the mouth opens and closes |
| Options | speed 0.5 and 2 give twice and half the length, volume, pauses, seeds: the same seed gives the same samples |
| Speed | written down, not judged: it depends on the device and on what else runs |
| The rest | cancelling, freeing, the `.wav` file byte by byte, wrong arguments, `PiperSpeaker`, shutting down and starting again |
| Pages | a conversation, the text page, a crowd |

| Platform | Command (from the repository, Git Bash) |
|---|---|
| Windows | `powershell -File tools/windows/pp_build.ps1`, then `tools/windows/pp_run.ps1` |
| macOS | `bash tools/mac/pp_run_mac.sh` on a Mac |
| Linux | `bash tools/linux_run.sh` |
| HTML5 | `bash tools/web/build_wasm.sh`, then `bash tools/web/run_web.sh` |
| Android | `tools/windows/pp_android_libs.ps1`, then `tools/windows/pp_android.ps1 -Autotest`; `tools/mac/pp_android_run.sh` runs the APK on an emulator |
| iOS | `bash tools/mac/pp_ios_build.sh` on a Mac: builds and links, runs nothing |

Two tools without GameMaker, in `tools/cli`: `say` writes a text to a `.wav` file, `stress` says random texts for some
minutes and stops when one hangs.

## How well is it understood?

A speech recogniser (Whisper) wrote down what the voices said, and the words were compared with the text. Word error rate:

| Voice | Wrong words |
|---|---|
| en_GB-vctk (speaker 5) | 1.3% |
| en_US-kristin | 2.5% |
| en_US-joe | 3.2% |
| es_ES-davefx | 3.4% |
| es_ES-sharvard (speaker 1) | 3.4% |
| es_ES-carlfm (x_low) | 5.2% |
| es_MX-ald | 9.5% |

That measures how clear the words are, not how natural they sound. The recogniser makes mistakes of its own. Nobody has
listened to the voices and judged them yet.

The pieces that are streamed were compared with the same sentences made in one go: the same length, and never more than 1
of 32768 apart.
