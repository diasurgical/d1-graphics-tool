# Sounds for a Monster

This guide gives a monster its own sounds: which files the game looks for, when it plays them, and how to connect them
to the monster. The example is the wooden mannequin of [Rendering a
Monster](../3d-rendering/rendering-a-monster.md), which borrows the voice of the zombie until now.

## The files

A monster has two sounds for each thing it does, and the game picks one of the two at random. The names work like those
of the [animations](../sprites/creating-a-sprite.md#the-animations-of-a-monster), with a 1 or 2 after the letter. These
are the ones of the mannequin, click them to listen:

| Letter | Played | Files |
| --- | --- | --- |
| `a` | When the attack lands, also if it misses | [`mannequina1.wav`](../../assets/sounds/mannequin/mannequina1.wav), [`mannequina2.wav`](../../assets/sounds/mannequin/mannequina2.wav) |
| `h` | When it takes damage and survives | [`mannequinh1.wav`](../../assets/sounds/mannequin/mannequinh1.wav), [`mannequinh2.wav`](../../assets/sounds/mannequin/mannequinh2.wav) |
| `d` | When it dies, as the animation starts | [`mannequind1.wav`](../../assets/sounds/mannequin/mannequind1.wav), [`mannequind2.wav`](../../assets/sounds/mannequin/mannequind2.wav) |
| `s` | With its special ability, only if `hasSpecialSound` is `true` | |

All of them have to be there. If you only have one sound for something, save it under both numbers. Monsters have no
sounds for standing and walking.

## What to aim for

| | |
| --- | --- |
| Format | WAV (PCM) or MP3 |
| Channels | Mono. The game places the sound to the left or right by itself, and makes it quieter with the distance |
| Sample rate | 22050 Hz, like the sounds of the game. Others work too |
| Volume | As loud as it goes without distortion, with the peak near 0 dB, like the sounds of the game |
| Length | About 0.3 to 0.9 seconds for an attack, 0.4 to 0.8 for a hit and 1 to 1.5 for a death |

- **Start at once.** Cut off any silence at the start, or the sound comes after the blow. MP3 can add a little silence
    of its own, so WAV is the better choice for these.
- **Keep the attack short and soft.** It's the sound the player hears most. A sound that is still playing isn't
    started again, not even by another monster of the same type, so in a group a long one leaves most attacks silent.
- **Follow the animation.** The attack sound starts on the frame that hits, `animFrameNum`, so leave out the swing
    before it. For a death, look up when the body lands. A frame is 0.05 seconds: the mannequin falls on its knees
    after 5 frames and on the floor after 10 to 12, so its sounds have a thud at 0.25 seconds and another at 0.5.

Most audio programs can save in this format. With [FFmpeg](https://ffmpeg.org/), it is:

```sh
ffmpeg -i attack.flac -ac 1 -ar 22050 -c:a pcm_s16le mannequina1.wav
```

Check the license of sounds you didn't record yourself. It has to allow sharing them as a part of your mod.

## Putting them in the game

Save the files next to the sprites of the monster:

```
mymod/
  monsters/mannequin/mannequina.cl2
  monsters/mannequin/mannequina1.wav
  monsters/mannequin/mannequina2.wav
  ...
```

Then set two columns in the row of the monster, in
[`monstdat.tsv`](../sprites/creating-a-sprite.md#telling-the-game-about-it):

| Column | Value | For the mannequin |
| --- | --- | --- |
| `soundSuffix` | The path in `monsters`, without the letter, number and extension. Empty means the same as `assetsSuffix` | Empty |
| `hasSpecialSound` | `true` if there are `s1` and `s2` files | `false` |

The names always end in `.wav` as far as the game is concerned, but it first looks for an MP3 with the same name.

Monsters can share sounds like they share sprites. To give the Ghoul the sounds of the mannequin, set its `soundSuffix`
to `mannequin\mannequin`.

To change the sounds of a monster of the game, you don't need the table. Save yours under the name of the original, such
as `mymod/monsters/zombie/zombiea1.wav`. The Ghoul, the Rotting Carcass and the Black Death use the same files, so they
change too.

## Trying it

Enable the mod and go to a level with the monster. In a [debug
build](../debug-mode/testing-with-the-console.md#fight-safely), you can call it with `dev.monsters.spawn("Zombie")`, or
the name your monster has. God mode kills with every blow, so turn it off to hear the hits.

If the game stops with "Audio file not found", the message has the path it was looking for. Compare it with the name of
your file, and check that both numbers are there.
