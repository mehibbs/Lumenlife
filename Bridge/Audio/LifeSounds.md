# The Sounding Sea · Wildlife and water

[Render the effects](render-life.cjs) · [Sample counts](LifeSounds.json) · [Landfall audio](README.md)

All 19 files use 48 kHz signed 16-bit PCM. Each has a private random stream in the offline renderer. The game uses the rendered sounds. They contain no music, external samples or recorded animal calls.

## The habitat

Listen to the low movement of the water first. Smaller pockets of air rise through that pressure. Near the surface the air breaks into foam and the retreating edge shifts loose grit. The approaching shower has close impacts on top of a wider curtain of rain. Its thunder belongs to the [separate film recording](README.md).

| Stereo loop | Duration | Sample peak dBFS | K-weighted level | Mono change | Seam in PCM steps, L / R |
| --- | ---: | ---: | ---: | ---: | ---: |
| [S_Drift](S_Drift.wav) | 37 s | −29.74 | −44.00 | −0.57 dB | 1 / −1 |
| [S_Foam](S_Foam.wav) | 29 s | −28.60 | −43.00 | −0.94 dB | −2 / −2 |
| [S_Drizzle](S_Drizzle.wav) | 19 s | −24.23 | −39.00 | −1.49 dB | 8 / −9 |

The underwater and shoreline details run on different cycles from the existing 24-second water beds. Each release wraps around a circular buffer. Short diffusion paths scatter the higher frequencies to both sides, with a complete warm-up cycle to retain reflections at the join. Both channels rotate together to start near a quiet crossing. No fade interrupts the water.

The K column combines both channels after the 48 kHz filters and offset in [ITU-R BS.1770](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I%21%21PDF-E.pdf). It is an ungated whole-file estimate in LUFS. Mono change compares the arithmetic channel average to the stereo RMS. Seam values are the first sample minus the last. All measurements here precede the Unreal codec, camera and player controls.

## The animals

Each gesture has two mono takes, named `S_<kind>1.wav` and `S_<kind>2.wav`. The changing air pockets use short, damped resonances. Fine grains of friction roughen a soft edge. Five paths return a small, dark reflection to the direct sound, leaving positioning to the game.

| Kind | Each take | Loudest 50 ms, dBFS RMS, 1 / 2 | Listen for |
| --- | ---: | ---: | --- |
| Feed | 300 ms | −30 / −30 | A small inward sip that closes quickly |
| Share | 460 ms | −27 / −27 | Two wet releases in succession |
| Give | 430 ms | −29 / −29 | A brush and a short outward trail |
| Take | 250 ms | −26 / −26 | The immediate edge of a shell and a softer recoil |
| Bud | 820 ms | −23 / −23 | The first intake, then the membrane opening at 236 or 198 ms |
| Loss | 860 ms | −27 / −27 | Air escaping into a deeper, softer wash |
| Scavenge | 490 ms | −27 / −27 | Loose fragments dragging against a dull edge |
| Pursuit | 520 ms | −24.7 / −24 | A moving wake with the catch at 61 or 97 ms |

When a meal and a birth coincide, the birth already contains its own intake. When both subjects draw energy at once, the immediate edge of Take and the later catch of Pursuit leave space for each other at a common start time.

## Repeat the checks

From the project root with Node.js, run `node Bridge/Audio/render-life.cjs --check`. This re-renders in memory, compares every WAV byte with the bank and verifies the frame map. It checks sample peaks, DC offset, level, stereo fold-down, loop joins, silent contact endpoints and the correlation between takes. The seam test compares the boundary step in each channel to the RMS of adjacent sample differences throughout that channel.

To regenerate the 19 WAVs and their JSON frame counts, run `node Bridge/Audio/render-life.cjs`. This overwrites those files. The other audio masters stay untouched. The release reference was rendered with Node.js 24.24.0 on Windows x64. The SHA-256 digest of the concatenated PCM data in manifest order, excluding the 44-byte headers, is `888fae648f4836415c3415d1d7af98842b5a96b2c557b13532ede19d8d0d261f`.
