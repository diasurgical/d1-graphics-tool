"""Composes the music of the mod from scratch: knocks on wood, marimba, plucked strings and low drones.

usage: python music.py <mod folder>        (needs numpy and ffmpeg)

Every track starts and ends in silence, as the game starts it over when it is done.
"""
import subprocess
import sys
from pathlib import Path

import numpy as np

RATE = 32000
OUT = Path(sys.argv[1]) / 'music'
# the scale: phrygian, dark because of its second note close to the first
SCALE = (0, 1, 3, 5, 7, 8, 10)


def pitch(root, step):
    """The frequency of a step of the scale above a root, which is a MIDI note"""
    return 440 * 2 ** ((root + 12 * (step // 7) + SCALE[step % 7] - 69) / 12)


class Track:
    def __init__(self, seconds, seed):
        self.n = int(seconds * RATE)
        self.length = seconds
        self.rng = np.random.default_rng(seed)
        self.dry = np.zeros((2, self.n))
        self.wet = np.zeros((2, self.n))

    def add(self, at, sound, gain, pan=0., echo=.4):
        """pan goes from -1 (left) to 1 (right), echo is how far away it is"""
        a = int(at * RATE)
        if a >= self.n:
            return
        sound = sound[:self.n - a] * gain
        for side, volume in enumerate((np.cos((pan + 1) * np.pi / 4), np.sin((pan + 1) * np.pi / 4))):
            self.dry[side, a:a + len(sound)] += sound * volume * (1 - echo)
            self.wet[side, a:a + len(sound)] += sound * volume * echo

    def noise(self, n, low, high):
        spectrum = np.fft.rfft(self.rng.standard_normal(n))
        f = np.fft.rfftfreq(n, 1 / RATE)
        return np.fft.irfft(spectrum / np.sqrt(1 + (low / np.maximum(f, 1)) ** 4) / np.sqrt(1 + (f / high) ** 4), n)

    def knock(self, f, hard=1.):
        """A club on wood: a few tones that don't fit together and die out fast"""
        t = np.arange(int(.5 * RATE)) / RATE
        x = sum(a * np.sin(2 * np.pi * f * r * t) * np.exp(-t * d) for r, a, d in ((1, 1, 22), (2.43, .5, 38), (4.1, .3 * hard, 60), (5.9, .2 * hard, 85)))
        x[:RATE // 50] += self.noise(RATE // 50, 600, 5000) * np.linspace(.5, 0, RATE // 50) * hard
        return x

    def marimba(self, f):
        t = np.arange(int(2 * RATE)) / RATE
        x = np.sin(2 * np.pi * f * t) * np.exp(-t * 3.2) + .28 * np.sin(2 * np.pi * f * 3.93 * t) * np.exp(-t * 11) + .08 * np.sin(2 * np.pi * f * 9.5 * t) * np.exp(-t * 30)
        x[:64] *= np.linspace(0, 1, 64)
        return x

    def string(self, f, seconds=3.):
        """A plucked string: noise that goes round and loses its sharpness"""
        n, period = int(seconds * RATE), RATE / f
        size = int(period)
        line = self.noise(size, 60, 1800)
        line -= line.mean()
        out = np.empty(n)
        for a in range(0, n, size):
            part = out[a:a + size]
            part[:] = line[:len(part)]
            line = .496 * (line + np.roll(line, 1))
        # the period is a whole number of samples, so correct the pitch afterwards
        out = np.interp(np.arange(int(n * .98)) * size / period, np.arange(n), out)
        return out / abs(out).max() * np.minimum(1, np.linspace(6, 0, len(out)))

    def drone(self, root, level, air=1.):
        """Low tones that drift, and some wind"""
        t = np.arange(self.n) / RATE
        for side in range(2):
            x = np.zeros(self.n)
            for k, (f, a) in enumerate(((pitch(root, 0), 1), (pitch(root, 0) * 1.006, .8), (pitch(root, 4), .4), (pitch(root, 7) * .997, .3), (pitch(root, 8), .1))):
                swell = .6 + .4 * np.sin(2 * np.pi * t * (.021 + .008 * k) + k * 1.9 + side)
                x += a * swell * np.sin(2 * np.pi * f * t + side * k)
            wind = self.noise(self.n, 90, 420)
            x += air * wind / wind.std() * .5 * (.5 + .5 * np.sin(2 * np.pi * t / 23 + side * 1.3))
            self.dry[side] += x * level

    def finish(self, name, level=-20, fade=4., room=3.):
        """Puts it in a stone hall, fades both ends and sets the average volume, in dB"""
        size = self.n + int(room * RATE)
        for side in range(2):
            n = int(room * RATE)
            echo = self.noise(n, 120, 2400) * np.exp(-np.arange(n) / RATE * 6.9 / room)
            echo /= np.sqrt((echo ** 2).sum())
            self.dry[side] += np.fft.irfft(np.fft.rfft(self.wet[side], size) * np.fft.rfft(echo, size), size)[:self.n] * 1.6
        x = self.dry
        n = int(fade * RATE)
        x[:, :n] *= np.linspace(0, 1, n) ** 1.5
        x[:, -n:] *= np.linspace(1, 0, n) ** 1.5
        x *= 10 ** (level / 20) / np.sqrt((x ** 2).mean())
        x = np.tanh(x * 1.1) / 1.1
        OUT.mkdir(parents=True, exist_ok=True)
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(RATE), '-ac', '2', '-i', '-', '-b:a', '80k', str(OUT / name)],
                       input=x.T.astype('<f4').tobytes(), check=True)
        print(name, f'{self.length:.0f} s, peak {abs(x).max():.2f}')


# ---------- the menu: a clock that a club keeps, with a theme over it
beat = 60 / 66
track = Track(32 * 2 * beat + 6, 1)
track.drone(26, .22, .6)
THEME = [0, None, 2, 1, 0, None, -3, None, 0, None, 2, 4, 5, 4, 1, None]
for bar in range(16):
    at = 2 + bar * 4 * beat
    track.add(at, track.knock(150), .8, -.2, .45)
    track.add(at + 2 * beat, track.knock(190), .5, .2, .45)
    if bar % 4 == 3:
        for k in range(3):
            track.add(at + (3 + k / 3) * beat, track.knock(240 + 30 * k), .3 + .1 * k, .5, .5)
    if bar >= 2:
        for k in range(2):
            step = THEME[(bar * 2 + k) % 16]
            if step is not None:
                track.add(at + k * 2 * beat, track.marimba(pitch(50, step)), .55, -.3, .5)
                if bar >= 8:
                    track.add(at + (k * 2 + 1) * beat, track.marimba(pitch(62, step + 2)), .25, .4, .6)
    if bar % 8 == 6:
        track.add(at, track.string(pitch(38, 0), 5), .5, 0, .5)
track.finish('dintro.mp3', -19)

# ---------- the town: a plucked string that takes its time, and a workshop in the distance
beat = 60 / 72
track = Track(24 * 4 * beat + 8, 2)
track.drone(38, .05, .8)
CHORDS = [(0, 2, 4), (5, 7, 9), (3, 5, 7), (0, 2, 4), (6, 8, 10), (5, 7, 9), (1, 3, 5), (0, 4, 7)]
MELODY = [7, None, 9, 8, 7, None, 4, None, 5, None, 7, 5, 4, None, None, None, 6, 7, 8, None, 9, None, 7, None, 8, 5, 3, None, 4, None, None, None]
for bar in range(24):
    at = 2 + bar * 4 * beat
    chord = CHORDS[bar % 8]
    for k, i in enumerate((0, 1, 2, 1, 0, 2, 1, 2)):
        late = track.rng.uniform(0, .025)
        track.add(at + k * beat / 2 + late, track.string(pitch(45, chord[i] - (7 if k == 0 else 0))), .34 if k else .5, -.35, .3)
    if bar >= 4:
        for k in range(4):
            step = MELODY[(bar * 4 + k) % 32]
            if step is not None:
                track.add(at + k * beat, track.string(pitch(57, step), 3.5) if bar < 16 else track.marimba(pitch(57, step)), .42, .3, .4)
    if bar % 3 == 1:
        for k in range(int(track.rng.integers(2, 5))):
            track.add(at + k * beat * .75, track.knock(track.rng.uniform(180, 320)), .13, .7, .85)
track.finish('dtowne.mp3', -22)


# ---------- the dungeon: less of everything. Deeper down it is lower, and there is more knocking
def dungeon(name, root, seconds, seed, knocks, notes, pulse=None):
    track = Track(seconds, seed)
    rng = track.rng
    track.drone(root, .2, 1.4)
    at = 5.
    while at < seconds - 8:
        # something knocks, somewhere
        f, pan, far = rng.uniform(90, 260), rng.uniform(-.8, .8), rng.uniform(.6, .95)
        times = int(rng.integers(1, 5))
        for k in range(times):
            track.add(at + k * rng.uniform(.28, .34), track.knock(f * rng.uniform(.97, 1.03), .6), rng.uniform(.25, .7), pan, far)
        at += rng.uniform(2.5, 8) / knocks
    at = 9.
    while at < seconds - 10:
        # a few notes that don't go anywhere
        step = int(rng.integers(-3, 6))
        for k in range(int(rng.integers(2, 5))):
            track.add(at, track.marimba(pitch(root + 24, step)), .32, rng.uniform(-.5, .5), .75)
            step += int(rng.choice((-2, -1, 1, 1, 3)))
            at += float(rng.choice((.6, .9, 1.2)))
        at += rng.uniform(6, 14) / notes
    if pulse:
        for k in range(int((seconds - 12) / pulse)):
            swell = np.sin(np.pi * k * pulse / (seconds - 12)) ** 2
            track.add(6 + k * pulse, track.knock(62, .2), .9 * swell, 0, .4)
            track.add(6 + k * pulse + .24, track.knock(56, .2), .5 * swell, 0, .4)
    track.finish(name, -22, 5, 4)


dungeon('dlvla.mp3', 26, 96, 3, 1, 1)
dungeon('dlvlb.mp3', 25, 88, 4, 1.4, .8)
dungeon('dlvlc.mp3', 23, 88, 5, 1.2, .6, 2.4)
dungeon('dlvld.mp3', 21, 88, 6, 2, .9, 1.5)
