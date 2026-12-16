# Replacing the Music

The game has one track for each kind of level, one for the town and one for the menu. To replace one, save yours under
its name in your [mod](../../getting-started/mod-setup.md#putting-the-mod-in-devilutionx), such as
`mymod/music/dtowne.wav`. Nothing else has to change.

## The tracks

| File in `music` | Played in | Length |
| --- | --- | --- |
| `dintro.wav` | Main menu | 1:32 |
| `dtowne.wav` | Town | 4:49 |
| `dlvla.wav` | Cathedral | 4:25 |
| `dlvlb.wav` | Catacombs, and the ending of the game | 5:49 |
| `dlvlc.wav` | Caves | 5:00 |
| `dlvld.wav` | Hell | 4:14 |
| `dlvlf.wav` | Hive (Hellfire) | 3:59 |
| `dlvle.wav` | Crypt (Hellfire) | 2:36 |

The maps of the quests play the track of their kind of level. You can't add tracks, or give a single level its own.

The shareware version has `sintro.wav` for the menu, `stowne.wav` for the town and `slvla.wav` for the dungeon instead.

## Format

Save the track as WAV (PCM) or MP3, in mono or stereo. Yours can have any length. The originals are WAV files at 22050 Hz,
but 44100 Hz works too.

- **WAV or MP3.** A WAV takes 5 to 10 MB per minute at 44100 Hz, an MP3 about 1 MB. The game looks for `dtowne.mp3`
    before `dtowne.wav`, and uses it even if the WAV is in your mod and the MP3 is in another one. So only keep one of the
    two in your mod.
- **Volume.** Leave room for the sounds of the game. The average volume of the original tracks is between -17 and
    -25 dB, which is a lot quieter than most finished songs.

With [FFmpeg](https://ffmpeg.org/), this shows the average as `mean_volume`, and then makes the track 6 dB quieter:

```sh
ffmpeg -i mytrack.flac -af volumedetect -f null -
ffmpeg -i mytrack.flac -af volume=-6dB -c:a pcm_s16le dtowne.wav
```

## Looping

The track repeats for as long as the player is there. It goes back to the very beginning, there are no loop points, so
an introduction is heard every time. There are two ways to make it work:

- **Fade.** Start and end in silence, or close to it. Most of the original tracks do this, and it works with both formats.
- **A seamless loop.** Cut the track so that the end leads into the beginning. Use WAV for this, as an MP3 can have a
    short silence at both ends.

The music goes on when the player moves between two levels of the same kind. On any other level, the new track starts
from the beginning.

## Trying it

Enable the mod and visit the town or a level of that kind. In a [debug
build](../debug-mode/testing-with-the-console.md), `dev.level.warp.dungeon(5)` takes you to the first level of the
catacombs, for example. If there's no music at all, check that it isn't turned off in the settings. A track that can't
be loaded stays silent, without an error.
