"""
Generate cinematic audio samples for a sampler VST3 instrument.
Produces 12 cinematic samples as 44100Hz 24-bit WAV stereo files
plus a mapping.json for the sampler.
"""

import numpy as np
import soundfile as sf
import json
import os

SAMPLE_RATE = 44100
OUTPUT_DIR = os.path.join(os.path.dirname(os.path.dirname(__file__)), "Resources", "cinematic_samples", "samples")
MAPPING_PATH = os.path.join(os.path.dirname(os.path.dirname(__file__)), "Resources", "cinematic_samples", "mapping.json")


def midi_to_freq(midi_note):
    return 440.0 * (2.0 ** ((midi_note - 69) / 12.0))


def normalize_to_db(signal, db=-3.0):
    peak = np.max(np.abs(signal))
    if peak > 0:
        target = 10.0 ** (db / 20.0)
        signal = signal * (target / peak)
    return signal


def make_stereo(mono, width=0.1):
    """Create stereo from mono with slight width variation."""
    n = len(mono)
    t = np.linspace(0, 1, n)
    # Slight amplitude and phase difference between channels
    mod_l = 1.0 + width * np.sin(2 * np.pi * 0.3 * t)
    mod_r = 1.0 + width * np.sin(2 * np.pi * 0.3 * t + np.pi * 0.5)
    left = mono * mod_l
    right = mono * mod_r
    return np.column_stack([left, right])


def apply_fades(signal, fade_in_samples, fade_out_samples):
    n = len(signal)
    if signal.ndim == 2:
        for ch in range(signal.shape[1]):
            signal[:fade_in_samples, ch] *= np.linspace(0, 1, fade_in_samples)
            signal[-fade_out_samples:, ch] *= np.linspace(1, 0, fade_out_samples)
    else:
        signal[:fade_in_samples] *= np.linspace(0, 1, fade_in_samples)
        signal[-fade_out_samples:] *= np.linspace(1, 0, fade_out_samples)
    return signal


def save_wav(filename, data, sr=SAMPLE_RATE):
    path = os.path.join(OUTPUT_DIR, filename)
    sf.write(path, data, sr, subtype='PCM_24')
    print(f"  Saved: {filename} ({data.shape[0] / sr:.1f}s, {data.shape})")
    return filename


# ---- Sample generators ----

def gen_deep_drone_c1():
    """Deep Drone C1 (MIDI 24)"""
    dur = 4.0
    n = int(dur * SAMPLE_RATE)
    t = np.linspace(0, dur, n, endpoint=False)
    freq = midi_to_freq(24)  # C1

    # Fundamental + detuned layer
    sig = 0.6 * np.sin(2 * np.pi * freq * t)
    sig += 0.3 * np.sin(2 * np.pi * (freq * 1.003) * t)
    sig += 0.2 * np.sin(2 * np.pi * (freq * 0.998) * t)
    sig += 0.15 * np.sin(2 * np.pi * (freq * 2.001) * t)  # octave harmonic

    # Slow amplitude LFO
    lfo = 0.7 + 0.3 * np.sin(2 * np.pi * 0.4 * t)
    sig *= lfo

    stereo = make_stereo(sig, width=0.08)
    stereo = apply_fades(stereo, int(0.5 * SAMPLE_RATE), int(1.0 * SAMPLE_RATE))
    stereo = normalize_to_db(stereo)
    return save_wav("deep_drone_C1.wav", stereo)


def gen_dark_pad_d2():
    """Dark Pad D2 (MIDI 38)"""
    dur = 3.0
    n = int(dur * SAMPLE_RATE)
    t = np.linspace(0, dur, n, endpoint=False)
    freq = midi_to_freq(38)  # D2

    # Multiple detuned sines for chorus-like beating
    sig = np.zeros(n)
    detunes = [0.995, 0.998, 1.0, 1.002, 1.005]
    for i, det in enumerate(detunes):
        phase = np.random.uniform(0, 2 * np.pi)
        sig += 0.3 * np.sin(2 * np.pi * freq * det * t + phase)
    # Add sub octave for warmth
    sig += 0.2 * np.sin(2 * np.pi * freq * 0.5 * t)
    # Add soft second harmonic
    sig += 0.1 * np.sin(2 * np.pi * freq * 2.0 * t)

    stereo = make_stereo(sig, width=0.12)
    stereo = apply_fades(stereo, int(0.3 * SAMPLE_RATE), int(0.8 * SAMPLE_RATE))
    stereo = normalize_to_db(stereo)
    return save_wav("dark_pad_D2.wav", stereo)


def gen_sub_bass_e1():
    """Sub Bass E1 (MIDI 28)"""
    dur = 2.0
    n = int(dur * SAMPLE_RATE)
    t = np.linspace(0, dur, n, endpoint=False)
    freq = midi_to_freq(28)  # E1

    # Sine + slight harmonics
    sig = 0.8 * np.sin(2 * np.pi * freq * t)
    sig += 0.15 * np.sin(2 * np.pi * freq * 2 * t)
    sig += 0.05 * np.sin(2 * np.pi * freq * 3 * t)

    # Quick attack, long exponential release envelope
    env = np.exp(-t * 1.5)
    env[:int(0.01 * SAMPLE_RATE)] = np.linspace(0, 1, int(0.01 * SAMPLE_RATE))
    sig *= env

    stereo = make_stereo(sig, width=0.05)
    stereo = apply_fades(stereo, int(0.01 * SAMPLE_RATE), int(0.2 * SAMPLE_RATE))
    stereo = normalize_to_db(stereo)
    return save_wav("sub_bass_E1.wav", stereo)


def gen_tension_riser_f2():
    """Tension Riser F2 (MIDI 41)"""
    dur = 3.0
    n = int(dur * SAMPLE_RATE)
    t = np.linspace(0, dur, n, endpoint=False)
    freq_start = midi_to_freq(41)  # F2
    freq_end = midi_to_freq(65)    # Rise up ~2 octaves

    # Exponential pitch sweep
    freq_sweep = freq_start * (freq_end / freq_start) ** (t / dur)
    phase = 2 * np.pi * np.cumsum(freq_sweep) / SAMPLE_RATE
    sig = 0.5 * np.sin(phase)

    # Filtered noise rising
    noise = np.random.randn(n) * 0.3
    # Simple rising filter via amplitude envelope on noise
    noise_env = np.linspace(0.05, 0.5, n)
    noise *= noise_env

    # Combine
    sig = sig + noise

    # Rising amplitude envelope
    amp_env = np.linspace(0.2, 1.0, n) ** 0.5
    sig *= amp_env

    stereo = make_stereo(sig, width=0.15)
    stereo = apply_fades(stereo, int(0.1 * SAMPLE_RATE), int(0.3 * SAMPLE_RATE))
    stereo = normalize_to_db(stereo)
    return save_wav("tension_riser_F2.wav", stereo)


def gen_impact_hit_g1():
    """Impact Hit G1 (MIDI 31)"""
    dur = 2.0
    n = int(dur * SAMPLE_RATE)
    t = np.linspace(0, dur, n, endpoint=False)
    freq = midi_to_freq(31)  # G1

    # Noise burst with fast decay
    noise = np.random.randn(n) * 0.6
    noise_env = np.exp(-t * 15.0)
    noise *= noise_env

    # Low sine thump with pitch drop
    freq_drop = freq * np.exp(-t * 3.0) + freq * 0.5
    phase = 2 * np.pi * np.cumsum(freq_drop) / SAMPLE_RATE
    thump = 0.8 * np.sin(phase)
    thump_env = np.exp(-t * 2.5)
    thump *= thump_env

    sig = noise + thump

    stereo = make_stereo(sig, width=0.1)
    stereo = apply_fades(stereo, int(0.005 * SAMPLE_RATE), int(0.5 * SAMPLE_RATE))
    stereo = normalize_to_db(stereo)
    return save_wav("impact_hit_G1.wav", stereo)


def gen_ethereal_pad_a3():
    """Ethereal Pad A3 (MIDI 57)"""
    dur = 3.0
    n = int(dur * SAMPLE_RATE)
    t = np.linspace(0, dur, n, endpoint=False)
    freq = midi_to_freq(57)  # A3

    # Soft sine waves with slow vibrato
    vibrato = 4.0 * np.sin(2 * np.pi * 4.5 * t)  # vibrato depth ~4Hz rate ~4.5Hz
    sig = 0.5 * np.sin(2 * np.pi * (freq + vibrato) * t)
    sig += 0.3 * np.sin(2 * np.pi * (freq * 2.001 + vibrato * 0.5) * t)
    sig += 0.15 * np.sin(2 * np.pi * (freq * 3.002) * t)

    # Dreamy slow amplitude modulation
    am = 0.8 + 0.2 * np.sin(2 * np.pi * 0.5 * t)
    sig *= am

    stereo = make_stereo(sig, width=0.15)
    stereo = apply_fades(stereo, int(0.3 * SAMPLE_RATE), int(0.6 * SAMPLE_RATE))
    stereo = normalize_to_db(stereo)
    return save_wav("ethereal_pad_A3.wav", stereo)


def gen_string_pad_c3():
    """String-like Pad C3 (MIDI 48)"""
    dur = 3.0
    n = int(dur * SAMPLE_RATE)
    t = np.linspace(0, dur, n, endpoint=False)
    freq = midi_to_freq(48)  # C3

    # Additive synthesis: fundamental + harmonics with slight detuning
    sig = np.zeros(n)
    harmonics = [1, 2, 3, 4, 5, 6, 7, 8]
    amps = [1.0, 0.6, 0.4, 0.25, 0.15, 0.1, 0.07, 0.04]
    for h, a in zip(harmonics, amps):
        detune = 1.0 + np.random.uniform(-0.003, 0.003)
        sig += a * np.sin(2 * np.pi * freq * h * detune * t)

    # Slight vibrato for realism
    vib = 2.0 * np.sin(2 * np.pi * 5.5 * t)
    sig += 0.15 * np.sin(2 * np.pi * (freq + vib) * t)

    stereo = make_stereo(sig, width=0.12)
    stereo = apply_fades(stereo, int(0.2 * SAMPLE_RATE), int(0.5 * SAMPLE_RATE))
    stereo = normalize_to_db(stereo)
    return save_wav("string_pad_C3.wav", stereo)


def gen_dark_texture_e2():
    """Dark Texture E2 (MIDI 40)"""
    dur = 3.0
    n = int(dur * SAMPLE_RATE)
    t = np.linspace(0, dur, n, endpoint=False)
    freq = midi_to_freq(40)  # E2

    # Filtered noise with resonant sweep
    noise = np.random.randn(n)

    # Simulate resonant filter with modulated sine envelope on noise
    sweep_freq = freq * (1.0 + 2.0 * np.sin(2 * np.pi * 0.3 * t) ** 2)
    phase = 2 * np.pi * np.cumsum(sweep_freq) / SAMPLE_RATE
    resonance = np.sin(phase)

    # Apply resonance as amplitude modulation to noise
    sig = noise * 0.3 * (0.5 + 0.5 * resonance)

    # Add dark low sine
    sig += 0.4 * np.sin(2 * np.pi * freq * t)
    sig += 0.2 * np.sin(2 * np.pi * freq * 0.5 * t)

    stereo = make_stereo(sig, width=0.2)
    stereo = apply_fades(stereo, int(0.2 * SAMPLE_RATE), int(0.6 * SAMPLE_RATE))
    stereo = normalize_to_db(stereo)
    return save_wav("dark_texture_E2.wav", stereo)


def gen_metallic_bell_c4():
    """Metallic Bell C4 (MIDI 60)"""
    dur = 3.0
    n = int(dur * SAMPLE_RATE)
    t = np.linspace(0, dur, n, endpoint=False)
    freq = midi_to_freq(60)  # C4

    # FM synthesis: carrier + modulator
    mod_freq = freq * 3.51  # Inharmonic ratio for bell-like tone
    mod_index = 5.0 * np.exp(-t * 2.0)  # Decaying modulation index
    modulator = mod_index * np.sin(2 * np.pi * mod_freq * t)
    carrier = np.sin(2 * np.pi * freq * t + modulator)

    # Second partial
    mod2_freq = freq * 7.03
    mod2_index = 2.0 * np.exp(-t * 3.0)
    carrier2 = 0.3 * np.sin(2 * np.pi * freq * 2.0 * t + mod2_index * np.sin(2 * np.pi * mod2_freq * t))

    sig = carrier + carrier2

    # Bell envelope: bright attack, long decay
    env = np.exp(-t * 1.2)
    env[:int(0.002 * SAMPLE_RATE)] = np.linspace(0, 1, int(0.002 * SAMPLE_RATE))
    sig *= env

    stereo = make_stereo(sig, width=0.1)
    stereo = apply_fades(stereo, int(0.005 * SAMPLE_RATE), int(0.3 * SAMPLE_RATE))
    stereo = normalize_to_db(stereo)
    return save_wav("metallic_bell_C4.wav", stereo)


def gen_choir_pad_f3():
    """Choir-like Pad F3 (MIDI 53)"""
    dur = 3.0
    n = int(dur * SAMPLE_RATE)
    t = np.linspace(0, dur, n, endpoint=False)
    freq = midi_to_freq(53)  # F3

    # Formant synthesis for "ahh" vowel
    # Approximate formant frequencies for "ah": F1~730, F2~1090, F3~2440
    formants = [730, 1090, 2440]
    bandwidths = [90, 110, 170]
    formant_amps = [1.0, 0.5, 0.3]

    # Generate rich source signal (pulse-like via harmonics)
    source = np.zeros(n)
    for h in range(1, 20):
        source += (1.0 / h) * np.sin(2 * np.pi * freq * h * t)

    # Apply formant filtering via additive resonances
    sig = np.zeros(n)
    for f_freq, bw, amp in zip(formants, bandwidths, formant_amps):
        # Resonance simulation: modulate source with formant envelope
        resonance = amp * np.exp(-0.5 * ((np.fft.fftfreq(n, 1 / SAMPLE_RATE) - f_freq) / bw) ** 2)
        # Apply in frequency domain
        spectrum = np.fft.fft(source)
        filtered = np.fft.ifft(spectrum * (resonance + np.flip(resonance))).real
        sig += filtered

    # Add slight vibrato
    vib = 3.0 * np.sin(2 * np.pi * 5.0 * t)
    sig += 0.1 * np.sin(2 * np.pi * (freq + vib) * t)

    stereo = make_stereo(sig, width=0.15)
    stereo = apply_fades(stereo, int(0.3 * SAMPLE_RATE), int(0.6 * SAMPLE_RATE))
    stereo = normalize_to_db(stereo)
    return save_wav("choir_pad_F3.wav", stereo)


def gen_pulse_bass_g2():
    """Pulse Bass G2 (MIDI 43)"""
    dur = 2.0
    n = int(dur * SAMPLE_RATE)
    t = np.linspace(0, dur, n, endpoint=False)
    freq = midi_to_freq(43)  # G2

    # Sine wave with tremolo
    sig = np.sin(2 * np.pi * freq * t)
    sig += 0.3 * np.sin(2 * np.pi * freq * 2 * t)

    # Tremolo effect - rhythmic pulsing
    tremolo_rate = 4.0  # 4 Hz = pulsing rhythm
    tremolo = 0.4 + 0.6 * (0.5 + 0.5 * np.sin(2 * np.pi * tremolo_rate * t))
    sig *= tremolo

    # Slight decay envelope
    env = np.exp(-t * 0.3)
    sig *= env

    stereo = make_stereo(sig, width=0.08)
    stereo = apply_fades(stereo, int(0.01 * SAMPLE_RATE), int(0.3 * SAMPLE_RATE))
    stereo = normalize_to_db(stereo)
    return save_wav("pulse_bass_G2.wav", stereo)


def gen_high_atmosphere_c5():
    """High Atmosphere C5 (MIDI 72)"""
    dur = 3.0
    n = int(dur * SAMPLE_RATE)
    t = np.linspace(0, dur, n, endpoint=False)
    freq = midi_to_freq(72)  # C5

    # Multiple detuned high sines
    sig = np.zeros(n)
    np.random.seed(42)
    for i in range(6):
        detune = 1.0 + np.random.uniform(-0.008, 0.008)
        phase = np.random.uniform(0, 2 * np.pi)
        # Random amplitude modulation
        am_rate = np.random.uniform(0.2, 1.5)
        am_depth = np.random.uniform(0.1, 0.4)
        am = 1.0 - am_depth + am_depth * np.sin(2 * np.pi * am_rate * t + np.random.uniform(0, 2 * np.pi))
        sig += 0.25 * am * np.sin(2 * np.pi * freq * detune * t + phase)

    # Add shimmer: high octave
    sig += 0.1 * np.sin(2 * np.pi * freq * 2.003 * t)
    sig += 0.05 * np.sin(2 * np.pi * freq * 3.005 * t)

    stereo = make_stereo(sig, width=0.2)
    stereo = apply_fades(stereo, int(0.4 * SAMPLE_RATE), int(0.8 * SAMPLE_RATE))
    stereo = normalize_to_db(stereo)
    return save_wav("high_atmosphere_C5.wav", stereo)


def generate_mapping(filenames_and_roots):
    """Generate mapping.json with proper note zones covering 0-127."""
    # Sort by root note
    filenames_and_roots.sort(key=lambda x: x[1])

    samples = []
    n = len(filenames_and_roots)

    for i, (filename, root) in enumerate(filenames_and_roots):
        # Calculate zone boundaries
        if i == 0:
            lo = 0
        else:
            prev_root = filenames_and_roots[i - 1][1]
            lo = (prev_root + root) // 2 + 1

        if i == n - 1:
            hi = 127
        else:
            next_root = filenames_and_roots[i + 1][1]
            hi = (root + next_root) // 2

        samples.append({
            "file": f"samples/{filename}",
            "root_note": root,
            "lo_note": lo,
            "hi_note": hi,
            "lo_vel": 1,
            "hi_vel": 127,
            "loop_start": -1,
            "loop_end": -1,
            "loop_mode": "none"
        })

    mapping = {
        "instrument": "OBSIDIAN Cinematic",
        "sample_rate": 44100,
        "samples": samples
    }

    with open(MAPPING_PATH, 'w') as f:
        json.dump(mapping, f, indent=2)
    print(f"\nMapping saved to: {MAPPING_PATH}")
    print(f"  {n} zones covering MIDI 0-127")
    for s in samples:
        print(f"  {s['file']:40s} root={s['root_note']:3d}  range=[{s['lo_note']:3d}-{s['hi_note']:3d}]")


def main():
    os.makedirs(OUTPUT_DIR, exist_ok=True)
    print(f"Output directory: {OUTPUT_DIR}\n")
    print("Generating cinematic samples...\n")

    results = []

    print("1/12: Deep Drone C1 (MIDI 24)")
    results.append((gen_deep_drone_c1(), 24))

    print("2/12: Dark Pad D2 (MIDI 38)")
    results.append((gen_dark_pad_d2(), 38))

    print("3/12: Sub Bass E1 (MIDI 28)")
    results.append((gen_sub_bass_e1(), 28))

    print("4/12: Tension Riser F2 (MIDI 41)")
    results.append((gen_tension_riser_f2(), 41))

    print("5/12: Impact Hit G1 (MIDI 31)")
    results.append((gen_impact_hit_g1(), 31))

    print("6/12: Ethereal Pad A3 (MIDI 57)")
    results.append((gen_ethereal_pad_a3(), 57))

    print("7/12: String-like Pad C3 (MIDI 48)")
    results.append((gen_string_pad_c3(), 48))

    print("8/12: Dark Texture E2 (MIDI 40)")
    results.append((gen_dark_texture_e2(), 40))

    print("9/12: Metallic Bell C4 (MIDI 60)")
    results.append((gen_metallic_bell_c4(), 60))

    print("10/12: Choir-like Pad F3 (MIDI 53)")
    results.append((gen_choir_pad_f3(), 53))

    print("11/12: Pulse Bass G2 (MIDI 43)")
    results.append((gen_pulse_bass_g2(), 43))

    print("12/12: High Atmosphere C5 (MIDI 72)")
    results.append((gen_high_atmosphere_c5(), 72))

    print("\nGenerating mapping.json...")
    generate_mapping(results)

    print("\nDone! All 12 cinematic samples generated.")


if __name__ == "__main__":
    main()
