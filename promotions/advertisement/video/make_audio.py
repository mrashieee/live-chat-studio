#!/usr/bin/env python3
"""Synthesize an original 30s soundbed for the Live Chat Studio promo.

No samples or third-party audio: every sound is generated from math below.
Output: 48 kHz stereo WAV, 30 s, timed to the video timeline.
"""

from __future__ import annotations

import wave
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
SR = 48000
DURATION = 30.0
N = int(SR * DURATION)
rng = np.random.default_rng(20261230)

TAU = 2 * np.pi


def midi(n: float) -> float:
    return 440.0 * (2.0 ** ((n - 69.0) / 12.0))


def place(
    L: np.ndarray,
    R: np.ndarray,
    start: float,
    sig: np.ndarray,
    gain: float = 1.0,
    pan: float = 0.0,
    sig_r: np.ndarray | None = None,
) -> None:
    i0 = int(round(start * SR))
    if i0 >= N:
        return
    skip = 0
    if i0 < 0:
        skip = -i0
        i0 = 0
        sig = sig[skip:]
        if sig_r is not None:
            sig_r = sig_r[skip:]
    n = len(sig)
    if n <= 0:
        return
    end = min(N, i0 + n)
    k = end - i0
    if k <= 0:
        return
    if sig_r is None:
        # equal-power pan, pan in [-1, 1]
        ang = (pan + 1.0) * np.pi / 4.0
        gl, gr = np.cos(ang), np.sin(ang)
        L[i0:end] += sig[:k] * gain * gl
        R[i0:end] += sig[:k] * gain * gr
    else:
        L[i0:end] += sig[:k] * gain
        R[i0:end] += sig_r[:k] * gain


def smooth_env(n: int, attack: float, release: float, curve: float = 1.0) -> np.ndarray:
    a = max(1, int(attack * SR))
    r = max(1, int(release * SR))
    e = np.ones(n, dtype=np.float64)
    a = min(a, n)
    e[:a] = np.linspace(0, 1, a, endpoint=False) ** curve
    r = min(r, n)
    e[-r:] *= np.linspace(1, 0, r) ** 1.4
    return e


def pad_chord(
    notes: list[int], dur: float, gain: float = 0.05
) -> tuple[np.ndarray, np.ndarray]:
    n = int(dur * SR)
    t = np.arange(n) / SR
    L = np.zeros(n)
    R = np.zeros(n)
    env = smooth_env(n, 0.34, 0.55, 1.2)
    # slow breath
    breath = 1.0 + 0.045 * np.sin(TAU * 0.19 * t + 0.4)
    for idx, m in enumerate(notes):
        f = midi(m)
        for ch, det in ((0, -0.0022), (1, 0.0022)):
            ff = f * (1.0 + det)
            sig = np.zeros(n)
            for h, amp in ((1, 1.0), (2, 0.34), (3, 0.15), (4, 0.06), (5, 0.025)):
                ph = idx * 1.31 + h * 0.77 + ch * 0.6
                sig += amp * np.sin(TAU * ff * h * t + ph)
            if ch == 0:
                L += sig * (1.0 - 0.04 * idx)
            else:
                R += sig * (1.0 - 0.04 * idx)
    return L * env * breath * gain, R * env * breath * gain


def bass_note(freq: float, dur: float, gain: float = 0.20) -> np.ndarray:
    n = int(dur * SR)
    t = np.arange(n) / SR
    f = freq * (1.0 - 0.015 * np.exp(-t * 24.0))
    phase = TAU * np.cumsum(f) / SR
    sig = np.sin(phase) + 0.16 * np.sin(2 * phase) + 0.04 * np.sin(3 * phase)
    env = np.exp(-t * 2.5) * 0.72 + 0.28
    env *= np.clip(t / 0.012, 0, 1)
    rel = int(0.06 * SR)
    env[-rel:] *= np.linspace(1, 0, rel)
    return sig * env * gain


def pluck_note(
    freq: float, dur: float = 0.48, gain: float = 0.10, bright: float = 1.0
) -> np.ndarray:
    n = int(dur * SR)
    t = np.arange(n) / SR
    sig = np.sin(TAU * freq * t)
    sig += 0.38 * bright * np.sin(TAU * freq * 2 * t) * np.exp(-t / 0.075)
    sig += 0.16 * bright * np.sin(TAU * freq * 3 * t) * np.exp(-t / 0.040)
    env = np.exp(-t / 0.155) * np.clip(t / 0.004, 0, 1)
    rel = int(0.03 * SR)
    env[-rel:] *= np.linspace(1, 0, rel)
    return sig * env * gain


def kick(gain: float = 0.32) -> np.ndarray:
    dur = 0.36
    n = int(dur * SR)
    t = np.arange(n) / SR
    f = 44.0 + 105.0 * np.exp(-t * 36.0)
    phase = TAU * np.cumsum(f) / SR
    sig = np.sin(phase) * np.exp(-t * 11.0)
    click = rng.standard_normal(n) * np.exp(-t * 180.0) * 0.10
    return (sig + click) * gain * np.clip(t / 0.002, 0, 1)


def clap(gain: float = 0.09) -> np.ndarray:
    dur = 0.22
    n = int(dur * SR)
    t = np.arange(n) / SR
    noise = rng.standard_normal(n)
    # brighten via first difference
    hp = np.diff(noise, prepend=0.0)
    env = np.zeros(n)
    for delay, width, amp in (
        (0.0, 0.012, 0.55),
        (0.017, 0.015, 0.75),
        (0.034, 0.035, 1.0),
    ):
        i = int(delay * SR)
        tau = np.maximum(t[i:] - delay, 0)
        env[i:] += amp * np.exp(-tau / width)
    env += 0.25 * np.exp(-t / 0.11)
    return hp * env * gain * 0.35


def hat(gain: float = 0.028, decay: float = 0.022) -> np.ndarray:
    dur = 0.10
    n = int(dur * SR)
    t = np.arange(n) / SR
    noise = rng.standard_normal(n)
    hp = np.diff(noise, n=2, prepend=[0.0, 0.0])
    env = np.exp(-t / decay) * np.clip(t / 0.001, 0, 1)
    return hp * env * gain * 0.35


def impact(gain: float = 0.42) -> np.ndarray:
    dur = 1.1
    n = int(dur * SR)
    t = np.arange(n) / SR
    f = 38.0 + 78.0 * np.exp(-t * 7.0)
    phase = TAU * np.cumsum(f) / SR
    sub = np.sin(phase) * np.exp(-t * 3.4)
    noise = rng.standard_normal(n)
    # dark burst
    burst = (
        np.convolve(noise, np.ones(24) / 24.0, mode="same") * np.exp(-t * 14.0) * 0.6
    )
    sig = (sub + burst) * np.clip(t / 0.004, 0, 1)
    rel = int(0.1 * SR)
    sig[-rel:] *= np.linspace(1, 0, rel)
    return sig * gain


def riser(dur: float = 0.95, gain: float = 0.10) -> tuple[np.ndarray, np.ndarray]:
    n = int(dur * SR)
    t = np.arange(n) / SR
    p = t / dur
    env = (p**2.6) * (1.0 - np.clip((p - 0.93) / 0.07, 0, 1))
    n_l = rng.standard_normal(n)
    n_r = rng.standard_normal(n)
    # brighten with differences, mid/high focus
    nl = np.diff(n_l, prepend=0.0)
    nr = np.diff(n_r, prepend=0.0)
    # add airy sweep
    f = 280.0 + 1500.0 * (p**1.8)
    ph = TAU * np.cumsum(f) / SR
    tone = np.sin(ph) * 0.12
    L = (nl * 0.55 + tone) * env * gain
    R = (nr * 0.55 + np.sin(ph + 0.8) * 0.12) * env * gain
    return L, R


def click_sound(gain: float = 0.16) -> np.ndarray:
    dur = 0.09
    n = int(dur * SR)
    t = np.arange(n) / SR
    tone = np.sin(TAU * 940.0 * t) * np.exp(-t * 70.0)
    hi = np.diff(rng.standard_normal(n), prepend=0.0) * np.exp(-t * 140.0) * 0.45
    return (tone + hi) * gain


def blip(freqs: list[float], gain: float = 0.10) -> np.ndarray:
    dur = 0.5
    n = int(dur * SR)
    t = np.arange(n) / SR
    sig = np.zeros(n)
    for i, f in enumerate(freqs):
        st = i * 0.085
        tt = np.maximum(t - st, 0)
        sig += (
            np.sin(TAU * f * tt)
            * np.exp(-tt / 0.13)
            * np.where(t >= st, 1.0, 0.0)
            * (1.0 - 0.16 * i)
        )
    return sig * gain * np.clip(t / 0.004, 0, 1)


def bell_chord(
    notes: list[int], dur: float = 2.2, gain: float = 0.08
) -> tuple[np.ndarray, np.ndarray]:
    n = int(dur * SR)
    t = np.arange(n) / SR
    L = np.zeros(n)
    R = np.zeros(n)
    for idx, m in enumerate(notes):
        f = midi(m)
        for ch, det, pan in ((0, -0.0015, -0.25), (1, 0.0015, 0.25)):
            ff = f * (1 + det)
            sig = np.zeros(n)
            for h, amp, dec in (
                (1, 1.0, 0.9),
                (2.0, 0.42, 0.48),
                (3.01, 0.20, 0.32),
                (4.2, 0.08, 0.22),
            ):
                sig += (
                    amp
                    * np.sin(TAU * ff * h * t + idx * 0.7 + h * 0.3 + ch * 0.9)
                    * np.exp(-t / dec)
                )
            sig *= np.clip(t / 0.005, 0, 1)
            if ch == 0:
                L += sig * (1 - 0.1 * idx)
                R += sig * 0.25
            else:
                R += sig * (1 - 0.1 * idx)
                L += sig * 0.25
    rel = int(0.35 * SR)
    L[-rel:] *= np.linspace(1, 0, rel)
    R[-rel:] *= np.linspace(1, 0, rel)
    return L * gain, R * gain


def fft_convolve(sig: np.ndarray, ir: np.ndarray) -> np.ndarray:
    n = len(sig) + len(ir) - 1
    nfft = 1 << (n - 1).bit_length()
    out = np.fft.irfft(np.fft.rfft(sig, nfft) * np.fft.rfft(ir, nfft), nfft)[: len(sig)]
    return out


def main() -> None:
    L = np.zeros(N)
    R = np.zeros(N)
    padL = np.zeros(N)
    padR = np.zeros(N)
    pluckL = np.zeros(N)
    pluckR = np.zeros(N)
    drumL = np.zeros(N)
    drumR = np.zeros(N)
    wetL = np.zeros(N)
    wetR = np.zeros(N)

    chords = {
        "Dm": {"pad": [50, 57, 62, 65], "bass": 38, "arp": [62, 65, 69, 74]},
        "Bb": {"pad": [46, 53, 58, 62], "bass": 34, "arp": [58, 62, 65, 70]},
        "F": {"pad": [41, 48, 53, 57, 60], "bass": 41, "arp": [57, 60, 65, 69]},
        "C": {"pad": [48, 55, 60, 64], "bass": 36, "arp": [55, 60, 64, 67]},
    }
    progression = ["Dm", "Bb", "F", "C"] * 3 + ["Dm", "Bb", "F"]  # 15 bars x 2s

    # ---------- Pads + sub + arps ----------
    for bar, name in enumerate(progression):
        t0 = bar * 2.0
        ch = chords[name]
        pL, pR = pad_chord(ch["pad"], 2.45, gain=0.060 if bar < 4 else 0.068)
        place(padL, padR, t0 - 0.04, pL, 1.0, 0.0, pR)

        # Bass pulses on every beat (0.5s grid), lighter in intro, full in body, sustained at end.
        root = midi(ch["bass"])
        for b in range(4):
            bt = t0 + b * 0.5
            if bt < 0.25:
                continue
            if bt < 3.0:
                if b in (0, 2):
                    place(L, R, bt, bass_note(root, 0.55, gain=0.10), 1.0, 0.0)
            elif bt < 23.0:
                g = 0.16 if bt < 18.0 else 0.18
                place(
                    L,
                    R,
                    bt,
                    bass_note(root, 0.50, gain=g * (1.0 if b in (0, 2) else 0.78)),
                    1.0,
                    0.0,
                )
            elif bt < 26.5:
                if b in (0, 2):
                    place(L, R, bt, bass_note(root, 0.85, gain=0.15), 1.0, 0.0)
            else:
                place(
                    L,
                    R,
                    bt,
                    bass_note(root, 0.85, gain=0.12 * (1 - b * 0.16)),
                    1.0,
                    0.0,
                )

        # Arp plucks: 8th note grid = 0.25s.
        arp = ch["arp"]
        pattern = [0, 1, 2, 3, 2, 1, 2, 3]
        for step in range(8):
            st = t0 + step * 0.25
            if st < 0.75 or st > 26.45:
                continue
            if st < 3.0 and step not in (1, 3, 5, 7):
                continue
            if st >= 23.0 and step not in (0, 2, 4, 6):
                continue
            idx = pattern[step % len(pattern)]
            note = arp[idx]
            if st >= 18.0 and st < 23.0:
                note += 0
            gain = 0.070 if st < 3.0 else (0.080 if st < 23.0 else 0.058)
            bright = 0.85 if st < 23.0 else 0.55
            sig = pluck_note(midi(note), 0.46, gain=gain, bright=bright)
            pan = -0.32 if step % 2 == 0 else 0.32
            place(pluckL, pluckR, st, sig, 1.0, pan)
            # delay taps (dotted 8th = 0.375, 0.75, 1.125)
            for d_i, (dt, dg) in enumerate(
                ((0.375, 0.36), (0.75, 0.17), (1.125, 0.075))
            ):
                dpan = pan * (1 if d_i % 2 == 0 else -1) * 0.8
                place(pluckL, pluckR, st + dt, sig, dg, dpan)

    # ---------- Drums ----------
    # Intro: sparse pulse only after 1.5s.
    for beat in range(int(3.0 / 0.5)):
        bt = beat * 0.5
        if bt >= 0.0:
            if bt == 0.0:
                place(drumL, drumR, bt, impact(0.20), 1.0, 0.0)
    # Body 3.0 - 23.0: four-on-floor kick, claps on 2/4, hats on 8ths.
    t = 3.0
    while t < 23.0 - 1e-6:
        bar_pos = round((t - 3.0) % 2.0, 3)
        beat_idx = round(((t - 3.0) * 2) % 4)
        # 3.0 aligns on the half-beat grid; kick each beat (0.5s).
        if t < 23.0:
            kg = 0.26 if t < 18.0 else 0.30
            place(drumL, drumR, t, kick(kg), 1.0, 0.0)
        # clap on beats 2 and 4 of the 2s bar (beat_idx 1 and 3)
        if beat_idx in (1, 3):
            cg = 0.075 if t < 18.0 else 0.09
            place(drumL, drumR, t, clap(cg), 1.0, 0.10 if beat_idx == 1 else -0.10)
        # hats: 8th offbeats and quiet 16ths in OBS section
        if beat_idx % 2 == 0:
            pass
        place(drumL, drumR, t + 0.25, hat(0.023, 0.022), 1.0, 0.22)
        if t >= 18.0:
            place(drumL, drumR, t + 0.125, hat(0.011, 0.012), 1.0, -0.24)
            place(drumL, drumR, t + 0.375, hat(0.011, 0.012), 1.0, -0.24)
        t += 0.5
    # 23.0 - 26.5: halftime kick + light percussion.
    t = 23.0
    while t < 26.5 - 1e-6:
        place(drumL, drumR, t, kick(0.20), 1.0, 0.0)
        if int(round((t - 23.0) / 0.5)) % 4 == 3:
            place(drumL, drumR, t, clap(0.06), 1.0, 0.08)
        if int(round((t - 23.0) / 0.5)) % 2 == 0:
            place(drumL, drumR, t + 0.25, hat(0.020, 0.022), 1.0, -0.18)
        t += 0.5

    # ---------- Transitions: risers + impacts ----------
    transitions = [
        (3.0, 0.34),
        (8.0, 0.26),
        (13.0, 0.28),
        (18.0, 0.36),
        (23.0, 0.24),
        (26.5, 0.48),
    ]
    for tt, ig in transitions:
        rl, rr = riser(0.92, gain=0.105 if tt != 26.5 else 0.125)
        place(drumL, drumR, tt - 0.92, rl, 1.0, 0.0, rr)
        place(drumL, drumR, tt, impact(ig), 1.0, 0.0)

    # ---------- UI / OBS / end accents ----------
    place(wetL, wetR, 4.15, click_sound(0.15), 1.0, 0.0)
    place(wetL, wetR, 16.20, click_sound(0.15), 1.0, 0.0)
    # alert blip + counter tick inside OBS preview
    place(wetL, wetR, 20.27, blip([midi(76), midi(80)], gain=0.075), 1.0, 0.15)
    place(wetL, wetR, 20.92, click_sound(0.085), 1.0, -0.1)
    # end card chime
    bL, bR = bell_chord([65, 72, 77, 81], dur=2.3, gain=0.090)  # F4 C5 F5 A5
    place(wetL, wetR, 26.62, bL, 1.0, 0.0, bR)
    place(wetL, wetR, 27.46, blip([midi(81), midi(84)], gain=0.045), 1.0, 0.2)

    # ---------- Reverb + mix ----------
    ir_len = int(1.6 * SR)
    tt = np.arange(ir_len) / SR
    irL = rng.standard_normal(ir_len) * np.exp(-tt * 4.0)
    irR = rng.standard_normal(ir_len) * np.exp(-tt * 4.0)
    # soften impulse response (simple moving average)
    k = 6
    irL = np.convolve(irL, np.ones(k) / k, mode="same")
    irR = np.convolve(irR, np.ones(k) / k, mode="same")
    irL /= np.sqrt(np.sum(irL**2))
    irR /= np.sqrt(np.sum(irR**2))

    sendL = padL * 0.18 + pluckL * 0.42 + wetL * 0.35 + drumL * 0.10
    sendR = padR * 0.18 + pluckR * 0.42 + wetR * 0.35 + drumR * 0.10
    revL = fft_convolve(sendL, irL)
    revR = fft_convolve(sendR, irR)

    mixL = padL + pluckL * 0.95 + drumL + wetL + revL * 0.46 + L
    mixR = padR + pluckR * 0.95 + drumR + wetR + revR * 0.46 + R

    # Global fades.
    fade_in = int(0.15 * SR)
    fade_out = int(0.65 * SR)
    mixL[:fade_in] *= np.linspace(0, 1, fade_in)
    mixR[:fade_in] *= np.linspace(0, 1, fade_in)
    mixL[-fade_out:] *= np.linspace(1, 0, fade_out) ** 1.2
    mixR[-fade_out:] *= np.linspace(1, 0, fade_out) ** 1.2

    # Gentle soft-clip + peak control; final loudness polish happens in ffmpeg.
    peak = max(np.max(np.abs(mixL)), np.max(np.abs(mixR)))
    mixL = mixL / peak * 0.90
    mixR = mixR / peak * 0.90
    # Add a touch of stereo width via subtle side boost (mid-side safe).
    mid = (mixL + mixR) * 0.5
    side = (mixL - mixR) * 0.5 * 1.12
    mixL = mid + side
    mixR = mid - side
    peak2 = max(np.max(np.abs(mixL)), np.max(np.abs(mixR)))
    if peak2 > 0.98:
        mixL *= 0.98 / peak2
        mixR *= 0.98 / peak2

    pcm = np.empty(N * 2, dtype=np.int16)
    pcm[0::2] = np.clip(mixL, -1, 1) * 32767.0
    pcm[1::2] = np.clip(mixR, -1, 1) * 32767.0
    out = HERE / "soundtrack.wav"
    with wave.open(str(out), "wb") as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(SR)
        wf.writeframes(pcm.tobytes())
    rms = float(np.sqrt(np.mean((mixL**2 + mixR**2) * 0.5)))
    print(
        f"wrote {out} ({out.stat().st_size / 1024 / 1024:.1f} MB), peak={max(np.max(np.abs(mixL)), np.max(np.abs(mixR))):.3f}, rms={20 * np.log10(rms):.1f} dBFS"
    )


if __name__ == "__main__":
    main()
