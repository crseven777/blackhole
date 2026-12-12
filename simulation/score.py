"""Original 18-second stereo cue for the continuous approach shot."""
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt, fftconvolve

rate = 48000
t = np.arange(18 * rate) / rate
tau = np.pi * 2
rng = np.random.default_rng(1923)
mix = np.zeros((len(t), 2))


def rise(start, end):
    u = np.clip((t - start) / (end - start), 0, 1)
    return u*u*(3-2*u)


def place(signal, pan):
    mix[:, 0] += signal * np.sqrt(1-pan)
    mix[:, 1] += signal * np.sqrt(pan)


def air(n, lower, upper):
    filtered = sosfilt(butter(3, [lower, upper], fs=rate, btype="bandpass", output="sos"),
                       rng.normal(size=n))
    return filtered / filtered.std()


# A low double pedal, with the upper voices entering at different distances.
arc = rise(0, 13.8) * (1-rise(14, 18))
for midi, start, level in [(26,-2,.37),(38,-1,.28),(45,.1,.18),(52,1.6,.11),
                           (57,4.7,.12),(60,6,.075),(65,8.5,.061),(69,10.5,.054)]:
    freq = 440 * 2**((midi-69)/12)
    env = rise(start, start+3.6)*(.37+.72*arc)*(1-rise(14.1,17.7))
    for side in (-1, 1):
        phase = tau*freq*t*(1+side*.00095)+.055*np.sin(tau*.28*t+start)
        voice = sum(np.sin(k*phase+k*.11)*weight for k,weight in
                    [(1,1),(2,.31),(3,.157),(4,.093),(6,.039),(8,.023)])
        place(level*env*voice, .5+side*(.05 if freq<90 else .29))

# Soft metallic resonances and two broad pressure swells.
for onset, hz, pan in [(1.5,440,.31),(5.6,329.628,.76),(10.2,523.251,.4),(13.65,293.665,.51)]:
    dt = np.maximum(0,t-onset)
    for k, decay in [(1,2.1),(2.002,1.26),(2.997,.65),(5.012,.38)]:
        place(.067*rise(onset,onset+.11)*np.exp(-dt/decay)*np.sin(tau*hz*k*dt)/k,pan)
for onset in (3.6,13.6):
    dt = np.maximum(0,t-onset)
    phase = tau*(36.71*dt+7*(1-np.exp(-dt*2)))
    place(.32*rise(onset,onset+.17)*np.exp(-dt/1.5)*np.sin(phase),.5)

for ch in range(2):
    mix[:,ch] += air(len(t),42,104)*(.038+arc*.051)
    mix[:,ch] += air(len(t),240,1750)*(.002+.027*rise(7,13.6)*(1-rise(13.6,15.3)))
    # Different reflection patterns for the left and right channels.
    n=4*rate
    tail=air(n,100,5100)*np.exp(-np.arange(n)/rate*1.43)
    tail[:int(.052*rate)]=0
    tail*=.23/np.linalg.norm(tail)
    mix[:,ch] += fftconvolve(mix[:,ch],tail)[:len(t)]

mix *= (rise(0,.95)*(1-rise(15.4,17.98)))[:,None]
mix = np.tanh(mix*1.05)
mix *= .45 / np.max(np.abs(mix))
wavfile.write(Path(__file__).resolve().parents[1]/".deps/score.wav",rate,(32767*mix).astype(np.int16))
