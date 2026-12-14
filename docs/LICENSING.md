# Licences: what a closed-source commercial game can ship

Read 2026-12-12. This is a developer's reading of the licence texts, not legal advice.

**Short answer:** everything GMPiper puts into a game allows commercial, closed-source use, as long as you pick a voice
from the table below and show its credit. There is no GPL code or data in it, and espeak-ng is not used at all.

## The problem

| Part | Licence | In a closed-source game? |
|---|---|---|
| Piper, the original (`rhasspy/piper`) | MIT | its own code yes, but it needs espeak-ng to turn text into sounds |
| espeak-ng, piper-phonemize | GPL-3.0 (piper-phonemize is MIT but links espeak-ng) | no: linking it puts the whole game under the GPL |
| Piper's successor (`OHF-Voice/piper1-gpl`) | GPL-3.0 | no |
| The voices (`rhasspy/piper-voices`) | one licence per voice | some yes, some no |

Other ways that were looked at:

- **espeak-ng as a separate program:** disputed, and impossible on iOS, consoles and in browsers.
- **Another phonemizer with Piper's voices:** the voices only need phonetic letters as input, so any source of them works.
  This is the way taken here.

## What GMPiper uses instead

| Part | Licence | What it asks for |
|---|---|---|
| GMPiper: the engine, the text reader and the Spanish and English rules, written for this extension | free with credit ([LICENSE](../LICENSE)) | "Uses GMPiper by Kaguva Games" in the credits |
| ONNX Runtime 1.23.2 | MIT ([text](licenses/ONNXRuntime.txt)), plus its own third-party notices | both texts |
| CMU Pronouncing Dictionary (English words, and the model for unknown words made from it) | BSD style ([text](licenses/CMUdict.txt)) | the copyright notice in the credits or documentation |
| Noto Sans (the demo only) | SIL OFL 1.1 | its text beside the font |

No espeak-ng code, dictionary or output was used. The sounds that each voice expects were chosen with the phoneme
counts that the voices' authors publish in the voices' own `.onnx.json` files.

**What remains open.** The voices were *trained* on text that their authors had turned into phonemes with espeak-ng. The
GPL covers espeak-ng's code and data, and is generally not taken to cover what a program prints, so a model trained on
it is not seen as GPL. No court has ruled on that for speech models. The voices' authors publish them under the licences
below.

## Voices

"From" is the voice a model was fine-tuned from, as its model card says. A voice made from a non-commercial one
inherits the doubt, so those are on the "avoid" list. `python tools/fetch_voices.py --list` shows the same voices.

### Fine for a commercial game

| Voice | Licence | From | Credit |
|---|---|---|---|
| en_US-joe-medium *(demo)* | CC0 | rdh (CC0) | none needed |
| en_US-kristin-medium *(demo)* | public domain | scratch | none needed |
| en_US-norman-medium | public domain | scratch | none needed |
| en_US-ljspeech-medium, -high | public domain | scratch | none needed |
| en_US-john-medium | public domain | kristin | none needed |
| en_US-bryce-medium | public domain | a voice that was not released | none needed |
| en_US-libritts-high (904 speakers) | CC BY 4.0 | scratch | **required** |
| en_GB-cori-high | public domain | scratch | none needed |
| en_GB-cori-medium | CC BY 4.0 | hifi_tts_92 (CC BY 4.0) | **required** |
| en_GB-vctk-medium (109 speakers) *(demo)* | CC BY 4.0 | hifi_tts_92 (CC BY 4.0) | **required** |
| es_ES-davefx-medium *(demo)* | CC0 | rdh (CC0) | none needed |
| es_ES-carlfm-x_low *(demo)* | public domain | scratch | none needed |
| es_ES-sharvard-medium (2 speakers) | CC BY 3.0 | hifi_tts_92 (CC BY 4.0) | **required** |
| es_MX-ald-medium | Unlicense | rdh (CC0) | none needed |

Credit lines for the CC BY voices:

- vctk: "Voice: VCTK Corpus, University of Edinburgh, CC BY 4.0; based on Hi-Fi TTS, NVIDIA Corporation, CC BY 4.0. Changed: trained into a
  Piper voice."
- sharvard: "Voice: Sharvard Corpus, University of Edinburgh, CC BY 3.0; based on Hi-Fi TTS, NVIDIA Corporation, CC BY 4.0. Changed: trained
  into a Piper voice."
- cori (medium): "Voice: Cori Samuel, Hi-Fi TTS, NVIDIA Corporation, CC BY 4.0. Changed: trained into a Piper voice."
- libritts: "Voice: LibriTTS, CC BY 4.0. Changed: trained into a Piper voice."

### Only in part

| Voice | Why |
|---|---|
| en_US-arctic-medium | 18 speakers. Seven (awb, bdl, clb, jmk, ksp, rms, slt) have the CMU licence, which allows any use. The other eleven come without any licence statement: don't use those |

### Avoid

| Voice | Why |
|---|---|
| en_US-lessac, and every voice made from it (libritts_r, l2arctic and many others, also in other languages) | the Blizzard / Lessac recordings are for research only |
| en_US-ryan, and voices made from it (kathleen-low among them) | CC BY-NC-SA: not commercial |
| en_GB-alan | all rights reserved |
| en_US-hfc_female, hfc_male, en_GB-semaine | not commercial |
| fr_FR-tom (AGPL-3.0), hy_AM-gor (GPL-2.0) | copyleft |

For any other voice open its `MODEL_CARD` and check **two** things: the dataset's licence, and the voice it was fine-tuned
from. Many cards say "Finetuned from lessac".

GMPiper reads only English and Spanish text itself. Voices of other languages load, but need phonemes as input.

## Real people's voices

A licence for recordings says nothing about a person's right to their own voice. Don't present a character as the real
speaker, or put statements into that person's mouth.

## Privacy: why ONNX Runtime 1.23.2

Microsoft's official builds of newer versions (checked: 1.32.0) have a telemetry library inside ("1DS") on macOS, Linux
and Android. It is not in any of the 1.23.2 binaries GMPiper uses. On Windows 1.23.2 can still write trace events to
Windows' own event log (ETW); GMPiper switches that off when it starts. This was checked by searching the files, not by
watching network traffic. Look again before you raise the version.

GMPiper itself sends nothing anywhere. Text and audio stay on the device.
