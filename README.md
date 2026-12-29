# GMPiper

Speech for GameMaker, made on the player's device from any text, with the neural voices of
[Piper](https://github.com/rhasspy/piper). No internet, no server, no cost per word. Every function starts with `piper_`.

![A pirate and his parrot talk: the words and the mouths are made on the player's device](docs/pictures/ship.jpg)

- **Doesn't stop the game:** voices load and speech is made on another thread; the audio arrives in pieces while the rest
  is still being made.
- **Lip sync:** `piper_utterance_get_mouth()` gives how open, wide and round the mouth is at any moment. Phonemes and
  words have times too, for subtitles that follow the voice.
- **Options:** speed, expressiveness, rhythm, volume, pauses, a seed to get the same speech again, several speakers in one
  voice.
- **Out:** 16-bit samples in a buffer, or a `.wav` file.
- **English and Spanish text** is read by GMPiper itself: numbers, money, times, abbreviations, unknown words. Voices of
  other languages load, but need phonemes instead of text.
- **No GPL code.** Piper normally depends on espeak-ng (GPL), which a closed-source game can't ship. GMPiper replaces it.
  Read [docs/LICENSING.md](docs/LICENSING.md) before you pick a voice: **not every Piper voice allows commercial use.**

## When to use it

**A good choice for:**

- Characters that say text you can't record beforehand, such as player names or generated lines, without internet.
- Talking faces: it tells how open the mouth is at every moment, and gives the times of words for subtitles.

**Better with something else:**

- A fixed script: recorded voice files played with audio_play_sound need no voice model (28 to 114 MB each).
- Menus read aloud, or a small download: GMAccessibility speaks with the system's own voices.
- Live speech in web games: on a busy laptop the browser was slower than real time (0.1x to 0.3x), so make the lines beforehand.

## Status

Tested on 2026-12-12 with GameMaker runtime 2024.14.4.268 and the demo's self-test (302 checks; 303 since the first page came, on Windows and macOS, 2026-12-28).

| Platform | State |
|---|---|
| Windows x64 | passes |
| macOS, Apple silicon | passes. The Intel half of the libraries builds and has not run |
| Linux, Ubuntu 24.04 x64 | passes |
| Android, arm64 | passes on a real Pixel 9 (Android 17, 302 of 302) and an Android 15 emulator. armeabi-v7a and x86_64 build and have not run |
| iOS | passes on a real iPhone 13 (302 of 302) |
| HTML5 | passes in Edge (298 checks; the rest are about files). **Slow:** see Speed. No other browser and no phone tried yet |

Nobody has judged the voices by ear yet: a speech recogniser understood them ([docs/TESTING.md](docs/TESTING.md)).

## Quick start

```gml
// Create
voice = piper_voice_load("piper/en_US-joe-medium.onnx", undefined, function(_info)
{
    if (!_info.ready) show_debug_message(_info.error_message);
});
speaker = new PiperSpeaker(voice, { speed: 1.1 });   // from the script GMPiper_Tools
speaker.say("Good evening! The gate is closed, I'm afraid.");   // no need to wait for the voice

// Step
speaker.update();

// Draw
draw_ellipse(x - 20 - 10 * speaker.mouth.wide, y - 20 * speaker.mouth.open, x + 20 + 10 * speaker.mouth.wide, y + 20 * speaker.mouth.open, false);

// Clean Up
speaker.destroy();
piper_voice_free(voice);
```

Without `PiperSpeaker`, for example to make a sound once and play it many times:

```gml
piper_speak(voice, "Welcome back.", piper_speak_options({ speaker: 0, expressiveness: 0.8 }), function(_e)
{
    if (_e.event == PiperEventType.Finished)
    {
        buffer = piper_utterance_to_buffer(_e.utterance);       // 16-bit samples, one channel
        sound = audio_create_buffer_sound(buffer, buffer_s16, _e.sample_rate, 0, buffer_get_size(buffer), audio_mono);
        audio_play_sound(sound, 1, false);
        piper_utterance_save_wav(_e.utterance, game_save_id + "welcome.wav");
    }
    if (_e.event != PiperEventType.Audio) piper_utterance_free(_e.utterance);   // Finished, Cancelled or Failed: it is over
});
```

Inside a text, `[[pause 0.5]]` is half a second of silence and `[[həlˈoʊ]]` is phonemes. For names that are said wrong:
`piper_dictionary_set("Nightseek", "nˈaɪtsiːk")`; `piper_phonemize()` shows how a text is read now.

## Adding it to a game

1. Copy the extensions `GMPiper`, `GMONNXRuntime` and `ExtensionCore`, and the scripts `GMPiper_API`, `GMPiper_Tools`,
   `GMPiper_web`, `ExtensionCore_api` and `ExtensionCore_exports`.
2. The big files are not in this repository. This downloads them, each checked against a SHA-256:

   ```powershell
   python tools/fetch_onnxruntime.py
   python tools/fetch_voices.py
   python tools/fetch_voices.py --list
   ```

   Name voices to get only those: `python tools/fetch_voices.py en_US-kristin-medium`.
3. A voice is two included files, `.onnx` and `.onnx.json`. Ship only the ones you use. A game can also download a voice
   later: give its full path, or use `piper_voice_load_buffer()`.
4. Add the credits that [docs/LICENSING.md](docs/LICENSING.md) lists.
5. Android: minimum SDK 24 or newer. iOS: 15 or newer.

`GMONNXRuntime` holds only Microsoft's library and no functions, so another extension that needs ONNX Runtime 1.23.2 can
share it instead of shipping it twice.

### What it adds to a game

| | Size | What it is |
|---|---|---|
| Windows | 14 MB + 4 MB | onnxruntime.dll, GMPiper.dll |
| macOS | 75 MB + 8 MB | libonnxruntime.dylib, libGMPiper.dylib, both for Apple silicon and Intel |
| Linux | 22 MB + 4 MB | libonnxruntime.so, libGMPiper.so |
| Android | 24 MB arm64, 18 MB armv7 | Microsoft's Maven package `onnxruntime-android` and libGMPiper.so. An APK also gets Microsoft's x86 and x86_64 files (46 MB); a Play Store bundle delivers only the phone's own |
| iOS | 44 MB for the whole program of the demo, arm64 | linked into the game's program |
| HTML5 | 1.6 MB at the start, 12 MB with the first voice | GMPiper.js (zipped size), `datafiles/piper/web` (its Copy To is HTML5 only) |
| A voice | 28 MB (x_low), 63 MB (medium), 114 MB (high) | zipped about 8% smaller, x_low 33% |

In memory a voice takes about 60 to 150 MB, and a minute of speech 2.6 MB until you free it.

## Speed

From the demo's autotest. "Faster than real time" is how many seconds of speech are made in one second.

| Machine | Faster than real time | First sound after | Loading one voice |
|---|---|---|---|
| Mac mini, Apple M1 | 16x | 0.09 s | about 1 s |
| Windows PC, Core i7-7700HQ (2017) | 6x | 0.23 s | 2 to 5 s |
| Ubuntu 24.04, virtual machine on that PC | 2x | 0.8 s | a few seconds |
| Edge, on a laptop with all cores busy with builds | 0.1x to 0.3x | 2 to 7 s | 13 to 42 s |
| Pixel 9 (Android 17) | 8x | 0.24 s | 1.3 to 1.6 s |
| Android 15 emulator on the Mac mini (arm64) | 11x | 0.13 s | about 1 s |

Voice en_US-joe-medium, one sentence of 4.9 s, the default number of threads. All of these machines were
also busy with other work, so expect the same or better. No browser on a quiet
computer has been measured yet: in an HTML5 game, try it on your players' devices before you count on live speech, or
make the lines while something loads. The browser uses one thread, or up to four when the page is served cross-origin
isolated (COOP and COEP headers).

- **Speech is made one sentence after another,** also for several characters. Four characters who start together overlap
  only when the device is about four times faster than real time. Make lines ahead when that matters.
- A slow device runs out of audio in the middle of a sentence: `PiperSpeaker` then waits and goes on. `speaker.prebuffer`
  (seconds) makes it start later, with more in hand.
- x_low voices are less than half the size and about a third faster than medium ones (measured on the Mac), and sound
  duller (16 kHz).

## What to know

- **Voices and utterances are numbers.** Free utterances when you are done with them; `PiperSpeaker` does it for you.
- Functions that fail return a negative `PiperStatus`, and `piper_last_error()` says why in words.
- **Speech differs a little every time**, as with a person. Set `seed` to get the same again on the same device; another
  kind of processor gives the same lengths and timings, with samples that differ by rounding.
- `expressiveness` and `rhythm` 0 give the flattest voice, 1 is how the voice was made.
- English words that are not in the dictionary (134,000 words) are guessed from their letters. Check names by ear.
- `get_mouth` works while the rest of the text is still being made, and gives a closed mouth past the end.
- Read the licences of voices, not only of code: [docs/LICENSING.md](docs/LICENSING.md).

## The demo

`source/GMPiper_gml/GMPiper.yyp` has four pages: **The captain and Polly**, where it starts (a pirate and his
parrot argue about a treasure, with mouths that follow the sound), **A conversation** (three voices, two languages, moving mouths, subtitles
that follow), **Say anything** (type a text, change the options, see phonemes and the wave, save a `.wav`) and **A crowd**
(eight characters from one voice file with 109 speakers).

## For developers

| | |
|---|---|
| `extensions/GMPiper/source/spec.gmidl` | the API; `tools/extgen.sh` makes the glue from it, then `tools/gen_project.py` the GameMaker files |
| `source/src/core` | text reading, voices, engine: plain C++17, no platform code |
| `source/src/native`, `source/src/web` | the thread, files and ONNX Runtime; the browser's version of the same |
| `tools/g2p` | makes the English pronunciation data from CMUdict |
| `docs/TESTING.md` | the autotest and how to run it on each platform |

GMPiper: free to use, also in games you sell. Your game's credits must say "Uses GMPiper by Kaguva Games". See [LICENSE](LICENSE). The parts by others: [docs/LICENSING.md](docs/LICENSING.md).

## Support

GMPiper is free, also in games that you sell (see the licence). If it helps your game, you can support Kaguva Games
on Ko-fi: https://ko-fi.com/kaguva. Tips pay for new extensions and test devices. They are never required.
