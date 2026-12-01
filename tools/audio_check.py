"""Summarizes a WAV recorded with NCAABB10_AUDIO_DUMP (the game's 5.1 mix as it submits it, before
the SDK's mix): levels per channel, samples held at a ceiling (clipping or a limiter), the stereo
fold the SDK plays on a stereo device, dropouts and a timeline.
usage: python -I audio_check.py capture.wav [start_s [end_s]]

A dropout here is a 256-sample frame of exact silence on every channel between two frames with
sound: the game submitted nothing audible for 5.3 ms in the middle of a sound. Gaps the device
plays because the game was late (underruns) happen after the capture point; NCAABB10_PERF=1 logs
those ("perf audio").
"""
import array
import math
import operator
import struct
import sys

NAMES = ('FL', 'FR', 'C', 'LFE', 'SL', 'SR')
FRAME = 256
# rex::apu::StereoWeights: center and surrounds at -3 dB, LFE left out, then scaled to fit.
FOLD_SIDE = 0.70710678
FOLD_SCALE = 0.58578644


def db(x):
    return 20 * math.log10(x) if x > 0 else float('-inf')


def rms(x):
    return math.sqrt(math.fsum(map(operator.mul, x, x)) / len(x)) if len(x) else 0.0


def peak(x):
    return max(map(abs, x), default=0.0)


with open(sys.argv[1], 'rb') as f:
    data = f.read()
if data[:4] != b'RIFF' or data[8:12] != b'WAVE' or struct.unpack_from('<H', data, 20)[0] != 3:
    sys.exit('not a float WAV from NCAABB10_AUDIO_DUMP')
channels, rate = struct.unpack_from('<HI', data, 22)
if channels != 6:
    sys.exit(f'{channels} channels; NCAABB10_AUDIO_DUMP writes 6')
size = struct.unpack_from('<I', data, 40)[0]
samples = array.array('f')
samples.frombytes(data[44:44 + (min(size, len(data) - 44) // 24) * 24])
total = len(samples) // channels
start = int(float(sys.argv[2]) * rate) if len(sys.argv) > 2 else 0
end = min(int(float(sys.argv[3]) * rate), total) if len(sys.argv) > 3 else total
start = max(0, min(start, end))
ch = [samples[c::channels][start:end] for c in range(channels)]
n = end - start
print(f'{n / rate:.1f} s from {start / rate:.1f} s, {channels} channels, {rate} Hz')
if n == 0:
    sys.exit()

print('channel   rms dBFS  peak dBFS  held at peak')
for c, x in enumerate(ch):
    p = peak(x)
    # The same peak value on many samples is a hard ceiling (a clamp), not a waveform's top.
    held = x.count(p) + x.count(-p) if p > 0 else 0
    note = f'{held} ({held / rate * 1000:.0f} ms)' if held > 2 else '-'
    print(f'  {NAMES[c]:4}   {db(rms(x)):7.1f}    {db(p):7.1f}   {note}')

left = [fl + FOLD_SIDE * (c + sl) for fl, c, sl in zip(ch[0], ch[2], ch[4])]
right = [fr + FOLD_SIDE * (c + sr) for fr, c, sr in zip(ch[1], ch[2], ch[5])]
fold_peak = max(peak(left), peak(right)) * FOLD_SCALE
clipped = sum(1 for v in left if abs(v) * FOLD_SCALE >= 1) + \
          sum(1 for v in right if abs(v) * FOLD_SCALE >= 1)
headroom = (f'apu.gain up to {1 / fold_peak:.2f} would not clip here' if fold_peak
            else 'all silent')
print(f'stereo fold (apu.gain 1): rms L {db(rms(left) * FOLD_SCALE):.1f} R '
      f'{db(rms(right) * FOLD_SCALE):.1f} dBFS, peak {db(fold_peak):.1f} dBFS, '
      f'{clipped} samples clipped; {headroom}')

frames = n // FRAME
loud = []
for k in range(frames):
    a, b = k * FRAME, (k + 1) * FRAME
    loud.append(any(x[i] != 0.0 for x in ch for i in range(a, b)))
dropouts = [k for k in range(1, frames - 1) if not loud[k] and loud[k - 1] and loud[k + 1]]
longest = run = 0
for is_loud in loud:
    run = 0 if is_loud else run + 1
    longest = max(longest, run)
print(f'dropouts {len(dropouts)}' +
      (' at ' + ', '.join(f'{(start + k * FRAME) / rate:.2f}s' for k in dropouts[:8]) if dropouts else '') +
      f'; longest silence {longest * FRAME / rate:.1f} s')

print('timeline (10 s windows)   rms dBFS: FL    FR     C    SL    SR   peak')
window = rate * 10
for a in range(0, n, window):
    b = min(a + window, n)
    levels = [db(rms(ch[c][a:b])) for c in (0, 1, 2, 4, 5)]
    p = max(peak(ch[c][a:b]) for c in range(channels))
    print(f'  {(start + a) / rate:7.1f}s ' + ' '.join(f'{v:5.0f}' for v in levels) +
          f'  {db(p):5.1f}')
