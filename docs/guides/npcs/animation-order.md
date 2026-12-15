# Animation Order

Most towners don't play their frames from first to last. Griswold folds his arms, rocks on his feet for a while,
lets his arms drop, stands still, and folds them again, all from 16 frames. The `animOrder` column of `towners.tsv`
lists the frames in the order they are played, so a few frames make a long, varied animation.

![The 16 frames of Griswold, numbered as in the tool](../../assets/images/npcs/griswold-frames.png)

## Reading the list

The list is a row of frame numbers separated by commas. The game shows each one for `animDelay` ticks, then the next,
and starts over at the beginning after the last.

The numbers count from 0, while the tool numbers frames from 1. Frame 0 of the list is frame 1 in the tool, so add 1
to a number of the list to find its frame in the tool, and subtract 1 to put a frame of the tool in the list.

Griswold's list, with `animDelay` 3:

```
4,5,6,7,8,9,10,11,12,13,13,12,11,10,9,8,7,6,5,4,   (5 times)
4,5,6,7,8,9,10,11,12,13,14,15,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
1,2,3
```

- `4` to `13` and back are frames 5 to 14 in the tool: arms folded, rocking. Going there and back again makes the
    movement smooth without frames for the way back.
- `14,15` are frames 15 and 16: the arms drop.
- `0` fifteen times holds frame 1, so he stands still for 15 × 3 ticks, a bit over 2 seconds.
- `1,2,3` are frames 2 to 4: the arms fold again, which leads into `4`, the start of the list.

The whole list is 130 steps of 3 ticks: 19.5 seconds before it repeats.

A towner with an empty `animOrder`, like Gillian or Wirt, plays frames 0 to `animFrames` - 1 and starts over.

## Writing your own

1. Open the towner's sprite in the tool and step through the frames to see what each one shows.
2. Pick the frames for each part of the movement and write them down in the order they should play, with the
    numbers of the tool.
3. Subtract 1 from every number and write them in the `animOrder` column of your mod's `towners.tsv`, separated by
    commas without spaces.
4. Repeat a number to hold a frame, and play a run of frames backwards to return to where it started.
5. Load the town and watch it. Change `animDelay` to make all of it faster or slower: the whole animation takes the
    number of entries × `animDelay` × 50 ms.

For example, Wirt has 20 frames, an `animDelay` of 6 and no order. To make him rest between his movements, leaving
frame 1 on screen for 4 × 6 ticks, about a second:

```
0,0,0,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19
```

## Things to watch

- **Every number must be a frame of the sprite.** The game doesn't check them, and a number past the last frame
    draws garbage or crashes the game. If you replace a sprite with one with fewer frames, fix the list too, or empty
    it.
- **The list belongs to its sprite.** Griswold's list makes no sense for another sprite. When a
    [town made with Lua](../lua/creating-a-town.md) gives a towner another sprite with `anim`, the game drops the
    list and plays the new sprite from first to last.
- **Commas only.** A number with a space or another character before it is skipped, and the rest of the list moves
    up.
- **The cows** and the Complete Nut have their own animation, and their `animOrder` is not used.
