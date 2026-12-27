# BrainVave FM & Co. - OFFWORLD
**Resonance Series 03 | Cinematic ambient sound design for M-VAVE FM-1**

![OFFWORLD city](docs/card.png) ![BrainVave dashboard](docs/brainwave.png)

BrainVave is a reusable stereo soundscape and beat engine designed to complement other open FM-1 firmware. This independent derivative integrates OFFWORLD v0.7.0 by swtdr34mz. All eight polyphonic voices, the expressive brass/synth engine, city animation, chorus, delay, long reverb and MEMORY cloud are retained.

**0.1.2 Beta**: native build and host simulation verified; Rob confirmed perfect hardware operation and stock V15/custom firmware round trips on 27 December 2026. This is an independent open-source integration, not an endorsement or joint release by the upstream author.

- HOME + GLO switches between instruments; latched notes, cues and BrainVave automation continue independently.
- Stereo carrier and beat, ocean noise, physical rain and wind, 29 automation lanes.
- ALGORITHM on BrainVave SEQ controls 0–100% pitch pull. OFFWORLD's root follows a carrier octave while the original chord intervals and detuning remain intact. Beat frequency guides the slow drift.
- Silent startup, independent saves, animated graphics, credited edition-specific splash.
- No samples or recordings; procedural audio. Experimental creative sound design, not medical treatment.

Read [the user guide](USER-GUIDE.md). Back up firmware and presets, use a known compatible FM-1 flasher, keep MASTER low. Official V15 is recommended as a starting point. Do not force flash or interrupt an update. The tested device worked correctly; other revisions and interrupted-update recovery are unverified.

Full corresponding source is provided here. See [REBUILD.txt](REBUILD.txt), [verification](VERIFICATION.md), [licensing](LICENSING.md) and [upstream credits](UPSTREAM-CREDITS.md). Original [OFFWORLD](https://github.com/swtdr34mz-afk/OFFWORLD/tree/1e587ef49d42a73771b4e9a1191af6a54410e592) v0.7.0 by swtdr34mz and [BrainVave FM](https://github.com/SonicAirPollution/BrainVave-FM) standalone module 1.3. Combined source MPL-2.0; original notices and licenses preserved.

## 0.1.2
Restores graded BrainVave pitch-class illumination on the OFFWORLD page. Played/latched note LEDs remain independent. Original 0.1 binary is preserved separately. The maintainer confirmed the corrected build works on hardware. Tested package FM-1_64400, 616816 bytes, SHA-256 6e20bae8579c23c3afe92daebf7f57ff41a49a8431e9125f7f382d66dd8b50cf.
