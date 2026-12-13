# The first shared shelter

The 24-second Civilisation cue follows the camera from the friction of a frond against a paw to the sound of wind across the shore. Its story turns on a single quiet moment. The sound of fibres joining at 9.450 seconds survives the cut to a later visitor.

## Sources and timing

The music is Lumenlife's electronic performance of the opening of Ludwig van Beethoven's *Piano Sonata No. 14*, Op. 27 No. 2, first movement, from the public-domain [Cappi edition of 1802](https://commons.wikimedia.org/wiki/File:Sonata_quasi_una_fantasia.pdf). The stereo excerpt starts at 152.164 seconds in `S_FirstTide.wav`, or frame 7,303,872. Its timing and pitches stay intact. The master follows the camera with gain changes and a final fade. See [FirstTide.md](FirstTide.md) for the source rendering.

All additional sounds come from deterministically filtered noise. Short, irregular friction bursts travel across the stereo field. The low pressure of the wider shots stays near the centre for playback on small speakers.

| Film time | Sound direction |
| --- | --- |
| 0.00–5.70 s | A damp push and close leaf fibres move with the grip. |
| 5.70–11.00 s | The air quietens just before the catch. Two shorter, brighter contacts and falling droplets follow. |
| 11.00–16.00 s | The visitor brushes the edge. The canopy muffles the air. |
| 16.00–21.70 s | Wide coastal wind and the rising score accompany the title. |
| 21.70–24.00 s | The cue falls away into the live water bed. |

Play once at unity gain from film time zero. Duck the game's separate water loop during the cue and restore it as the camera settles. The fixed camera timing determines the contact sounds. No audio event feeds back into the simulation.

## Reproduction

Run `node render-weave.cjs` beside the supplied `S_FirstTide.wav`. The renderer checks the source SHA-256 and writes `S_Weave.wav` with exactly 1,152,000 stereo frames of 48 kHz, 16-bit PCM. Both endpoints are silent. The film and effects use a fixed clock regardless of the simulation speed.

FFmpeg 7.1 with `ebur128=peak=true` measured −25.3 LUFS integrated, 4.9 LU of loudness range and a −10.3 dB true peak on the master. The first 50 ms after the catch measure −25.0 dBFS RMS, up from −31.3 dBFS over the preceding 150 ms. The opening shot averages −28.1 dBFS RMS and the title shot averages −24.2 dBFS RMS. These measurements exclude the separate in-game water loop.

Master SHA-256 `17fb7c24aca5969f34ed56d336531ee788c6f6ab1ea49686a5cff025dc6c0d49`.
