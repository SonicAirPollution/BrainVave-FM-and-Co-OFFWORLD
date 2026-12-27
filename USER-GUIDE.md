# BrainVave FM & Co. — OFFWORLD 0.1.2 (beta candidate)

Independent integration of OFFWORLD v0.7.0 by swtdr34mz (MPL-2.0) with BrainVave FM 1.3. All sounds synthesized; no recordings. Original credits and licenses retained. Not endorsed by the upstream author. This is a hardware test candidate, not an approved catalogue release or therapeutic device.

## Getting started
Back up your existing firmware and presets. Use the Android FM1 Flasher with a known good data cable, MASTER low, official V15 recovery available. The ID is FM-1_64400. Boot opens BrainVave, both engines silent until started/played. Use stereo headphones at comfortable listening level for separated beat tones.

HOME + GLO switches between BrainVave and OFFWORLD. Release both before the next action. The hidden instrument keeps playing, including OFFWORLD latching and cues and BrainVave's automation. Leaving OFFWORLD releases non-latched physical notes. MIDI reaches OFFWORLD after it has been opened. MASTER controls both independent stereo buses; BrainVave is not processed by OFFWORLD's reverb, delay or chorus.

## BrainVave
HOME: K1 carrier 60–600 Hz, K2 beat 0–80 Hz, K3 white/pink/brown/off, K4 noise level. PRESET celestial and brainwave reference, ALGORITHM weather. SELECT cycles pages; tap PLAY to start/stop, FX to mute. LFO and ENV shape noise, ARP rain, LFO from rain page wind, ENV from rain page rain envelope. EDIT opens 29 automation lanes. White keys select steps, hold to toggle; black keys select banks/16/32/64 lengths, OCT adjusts count. K1 lane, K2 step, K3 value, K4 duration; PRESET seconds/minutes, ALGORITHM curve, GLO arm. First and last enabled by default. SAVE when both engines stopped and tails settled; lane and take memory are independent of OFFWORLD's settings. If save fails, stop OFFWORLD drones/cues/MEMORY, reduce rain/city and let tails decay.

SEQ ALGORITHM adjusts harmony PULL (0–100%, default 35). At 100% OFFWORLD's lowest held root is tuned to the nearest octave of the center carrier, preserving intervals and original detuning; pitch glides continuously when carrier changes. Example: C3 root with 200 Hz center pulls to 100 Hz. The beat gently guides slow tape-wander rate (beat/32 with bounded rate). PULL 0 or stopping BrainVave restores original tuning. This is a creative audio reference, not a medical effect.

## OFFWORLD
Press HOME+GLO; the original night-city animation and control pages appear. Play and hold keys. PLAY latches DRONE chords with a deep root; ARP EPIC layers root/fifth/octave; SEQ LOW HOLD; OCT changes octave. HOME MAIN, SEL SPLIT, GLO PRESSURE, EDIT GLIDE, FX WORLD, ENV CUES. K1 SWELL K2 DRIFT K3 SPACE K4 RAIN. PRESETS selects the original seven timbres; SELECT TONE and ALGORITHM VIBRATO. Tap REC for MEMORY freeze, hold REC for all notes off. HOME twice shows the control sheet. Stop the drone and cues, lower RAIN and CITY, allow tails to settle. OFFWORLD automatically saves settings during quiet moments with BrainVave stopped. See the upstream manual in app/docs/MANUAL.md.

## Test checklist
- Flash from stock V15; confirm USB identity and silent start.
- Start BrainVave at 200 Hz center, 7.83 Hz beat; switch to OFFWORLD, PLAY and chord, PULL 0 then 100; verify continuous playback and note release.
- Test full eight notes, FREEZE, rain, wind and chorus. Hardware CPU2 and real-time margin are unverified; reduce voices/FX if crackles occur.
- Test both pages, preset changes, SAVE with both engines stopped, reboot (no drone starts automatically).
- Leave to official V15 and reflash, then round trip to a different known custom firmware. Do not interrupt an update or force a flash.

## 0.1.2 key illumination
The BrainVave pitch-class guide is overlaid on OFFWORLD as well as the BrainVave page. Keys nearest the reference frequencies brighten through the 16-phase graded LED scan. Played or latched notes retain their original bright illumination. Automation step lights continue to have priority on the BrainVave EDIT lane page. This is a separate build with the same device identity FM-1_64400; real LEDs still need confirmation on hardware.

0.1.2 corrects the actual OFFWORLD frame call: the previous build still requested clearing the mask. Verify changing carrier, beat and automation while on OFFWORLD. Original played and latched keys remain fully lit. Real hardware confirmation is required.

Maintainer confirmation: perfect operation and round trips to stock V15 and a different custom firmware confirmed 27 December 2026. Other device revisions, worst-case CPU margin and interrupted-update recovery remain unverified.
