#!/usr/bin/env python3
"""
StemForge - Note Detection and Slicing Script

Detects note onsets in an audio stem, slices into individual samples,
performs pitch detection, and generates a mapping.json for sampler instruments.

Usage:
    python slice_notes.py --input <stem.wav> --output <output_dir> \
        [--type melodic|percussive] [--min_duration 0.05] [--silence_threshold -40]

Output (stdout):
    {"success": true, "mapping": "path/to/mapping.json", "num_samples": N}
    {"success": false, "error": "message"}

Progress is logged to stderr.
"""

import argparse
import json
import logging
import os
import sys
import traceback
from pathlib import Path

import librosa
import numpy as np
import soundfile as sf

logging.basicConfig(
    level=logging.INFO,
    format="[%(levelname)s] %(message)s",
    stream=sys.stderr,
)
logger = logging.getLogger("stemforge.slice")

# MIDI note names for logging
MIDI_NOTE_NAMES = [
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
]

# Fade duration in seconds for crossfades
FADE_DURATION_SEC = 0.01  # 10ms


def emit_json(data: dict) -> None:
    """Print a JSON object to stdout and flush."""
    print(json.dumps(data), flush=True)


def midi_note_name(midi_note: int) -> str:
    """Convert MIDI note number to human-readable name like C4, A#3."""
    octave = (midi_note // 12) - 1
    name = MIDI_NOTE_NAMES[midi_note % 12]
    return f"{name}{octave}"


def hz_to_midi(freq_hz: float) -> int:
    """Convert frequency in Hz to nearest MIDI note number."""
    if freq_hz <= 0:
        return 0
    midi = 12.0 * np.log2(freq_hz / 440.0) + 69.0
    return int(round(midi))


def rms_energy(audio: np.ndarray) -> float:
    """Compute RMS energy of an audio segment."""
    return float(np.sqrt(np.mean(audio ** 2)))


def amplitude_to_db(amplitude: float) -> float:
    """Convert amplitude to decibels."""
    if amplitude <= 0:
        return -120.0
    return 20.0 * np.log10(amplitude)


def apply_fade(audio: np.ndarray, sr: int, fade_in_sec: float, fade_out_sec: float) -> np.ndarray:
    """Apply linear fade-in and fade-out to an audio array."""
    audio = audio.copy()
    fade_in_samples = min(int(fade_in_sec * sr), len(audio) // 2)
    fade_out_samples = min(int(fade_out_sec * sr), len(audio) // 2)

    if fade_in_samples > 0:
        fade_in = np.linspace(0.0, 1.0, fade_in_samples, dtype=audio.dtype)
        if audio.ndim == 2:
            fade_in = fade_in[:, np.newaxis]
        audio[:fade_in_samples] *= fade_in

    if fade_out_samples > 0:
        fade_out = np.linspace(1.0, 0.0, fade_out_samples, dtype=audio.dtype)
        if audio.ndim == 2:
            fade_out = fade_out[:, np.newaxis]
        audio[-fade_out_samples:] *= fade_out

    return audio


def velocity_from_rms(rms_values: list[float]) -> list[int]:
    """
    Normalize a list of RMS energy values to MIDI velocity range [1, 127].
    """
    if not rms_values:
        return []

    rms_arr = np.array(rms_values, dtype=np.float64)
    max_rms = rms_arr.max()

    if max_rms <= 0:
        return [64] * len(rms_values)

    normalized = rms_arr / max_rms
    velocities = np.clip(np.round(normalized * 126 + 1), 1, 127).astype(int)
    return velocities.tolist()


def detect_onsets_melodic(
    y: np.ndarray,
    sr: int,
    silence_threshold_db: float,
) -> np.ndarray:
    """Detect note onsets for melodic content."""
    logger.info("Detecting onsets (melodic mode)")

    onset_frames = librosa.onset.onset_detect(
        y=y,
        sr=sr,
        units="samples",
        backtrack=True,
        hop_length=512,
        wait=int(0.03 * sr / 512),  # minimum 30ms between onsets
        pre_max=3,
        post_max=3,
        pre_avg=3,
        post_avg=5,
        delta=0.07,
    )

    logger.info("Raw onsets detected: %d", len(onset_frames))
    return onset_frames


def detect_onsets_percussive(
    y: np.ndarray,
    sr: int,
    silence_threshold_db: float,
) -> np.ndarray:
    """Detect note onsets for percussive content with higher sensitivity."""
    logger.info("Detecting onsets (percussive mode)")

    onset_frames = librosa.onset.onset_detect(
        y=y,
        sr=sr,
        units="samples",
        backtrack=True,
        hop_length=256,  # finer resolution for percussive hits
        wait=int(0.02 * sr / 256),  # minimum 20ms between onsets
        pre_max=1,
        post_max=1,
        pre_avg=1,
        post_avg=3,
        delta=0.03,  # lower threshold = higher sensitivity
    )

    logger.info("Raw onsets detected: %d", len(onset_frames))
    return onset_frames


def detect_pitch_pyin(
    y: np.ndarray,
    sr: int,
    fmin: float = 30.0,
    fmax: float = 4000.0,
) -> tuple[float, float]:
    """
    Detect the predominant pitch of an audio segment using pYIN.
    Returns (frequency_hz, confidence). Returns (0.0, 0.0) if no pitch detected.
    """
    f0, voiced_flag, voiced_prob = librosa.pyin(
        y,
        fmin=fmin,
        fmax=fmax,
        sr=sr,
        frame_length=2048,
        hop_length=512,
    )

    # Filter to voiced frames only
    valid_mask = voiced_flag & ~np.isnan(f0)
    if not np.any(valid_mask):
        return 0.0, 0.0

    valid_f0 = f0[valid_mask]
    valid_probs = voiced_prob[valid_mask]

    # Use weighted median for robustness
    sorted_indices = np.argsort(valid_f0)
    sorted_f0 = valid_f0[sorted_indices]
    sorted_weights = valid_probs[sorted_indices]
    cumulative = np.cumsum(sorted_weights)
    median_idx = np.searchsorted(cumulative, cumulative[-1] / 2.0)
    median_idx = min(median_idx, len(sorted_f0) - 1)

    freq = float(sorted_f0[median_idx])
    confidence = float(np.mean(valid_probs))

    return freq, confidence


def compute_note_zones(midi_notes: list[int]) -> list[tuple[int, int]]:
    """
    Compute (lo_note, hi_note) zones for each sample.
    Zone boundaries are the midpoints between adjacent unique detected pitches.
    Covers the full MIDI range [0, 127].
    Handles duplicate root notes correctly.
    """
    if not midi_notes:
        return []

    n = len(midi_notes)

    # Get sorted unique notes and their boundaries
    unique_sorted = sorted(set(midi_notes))
    num_unique = len(unique_sorted)

    # Build boundaries for each unique note
    note_to_zone = {}
    for i, note in enumerate(unique_sorted):
        if i == 0:
            lo = 0
        else:
            lo = (unique_sorted[i - 1] + note) // 2 + 1

        if i == num_unique - 1:
            hi = 127
        else:
            hi = (note + unique_sorted[i + 1]) // 2

        # Ensure lo <= hi and note is within zone
        lo = min(lo, note)
        hi = max(hi, note)
        note_to_zone[note] = (lo, hi)

    # Map each sample to its zone based on root note
    zones = []
    for note in midi_notes:
        zones.append(note_to_zone[note])

    return zones


def slice_audio(
    input_path: str,
    output_dir: str,
    instrument_type: str = "melodic",
    min_duration: float = 0.05,
    silence_threshold_db: float = -40.0,
) -> dict:
    """
    Detect onsets, slice audio into samples, detect pitch, and generate mapping.

    Returns the mapping dict.
    """
    input_path = os.path.abspath(input_path)
    output_dir = os.path.abspath(output_dir)

    if not os.path.isfile(input_path):
        raise FileNotFoundError(f"Input file not found: {input_path}")

    os.makedirs(output_dir, exist_ok=True)
    samples_dir = os.path.join(output_dir, "samples")
    os.makedirs(samples_dir, exist_ok=True)

    # Derive instrument name from the input filename
    instrument_name = Path(input_path).stem

    # Load audio
    logger.info("Loading audio: %s", input_path)
    audio_data, sr = sf.read(input_path, dtype="float32", always_2d=True)
    # audio_data shape: (samples, channels)
    num_channels = audio_data.shape[1]

    logger.info(
        "Audio: %d channels, %d samples, %d Hz, %.2f seconds",
        num_channels,
        audio_data.shape[0],
        sr,
        audio_data.shape[0] / sr,
    )

    # Create mono mix for analysis
    y_mono = np.mean(audio_data, axis=1)

    # Detect onsets
    if instrument_type == "percussive":
        onset_samples = detect_onsets_percussive(y_mono, sr, silence_threshold_db)
    else:
        onset_samples = detect_onsets_melodic(y_mono, sr, silence_threshold_db)

    if len(onset_samples) == 0:
        logger.warning("No onsets detected. Treating entire file as one sample.")
        onset_samples = np.array([0])

    # Ensure first onset starts at 0 or very close
    if onset_samples[0] > int(0.05 * sr):
        onset_samples = np.insert(onset_samples, 0, 0)

    # Remove duplicate onsets
    onset_samples = np.unique(onset_samples)

    # Build segment boundaries: each onset to the next (or end of file)
    total_samples_count = audio_data.shape[0]
    segments = []
    for i, start in enumerate(onset_samples):
        if i + 1 < len(onset_samples):
            end = int(onset_samples[i + 1])
        else:
            end = total_samples_count

        duration = (end - start) / sr
        if duration < min_duration:
            logger.debug(
                "Skipping short segment at %.3fs (%.3fs < %.3fs)",
                start / sr,
                duration,
                min_duration,
            )
            continue

        # Check if segment is above silence threshold
        seg_mono = y_mono[int(start):int(end)]
        seg_rms = rms_energy(seg_mono)
        seg_db = amplitude_to_db(seg_rms)

        if seg_db < silence_threshold_db:
            logger.debug(
                "Skipping silent segment at %.3fs (%.1f dB < %.1f dB)",
                start / sr,
                seg_db,
                silence_threshold_db,
            )
            continue

        segments.append((int(start), int(end)))

    logger.info("Valid segments after filtering: %d", len(segments))

    if len(segments) == 0:
        raise ValueError(
            "No valid audio segments found. Try lowering --silence_threshold or --min_duration."
        )

    # Process each segment
    sample_entries = []
    rms_values = []
    midi_notes = []

    for idx, (start, end) in enumerate(segments):
        seg_audio = audio_data[start:end]  # (samples, channels)
        seg_mono = y_mono[start:end]

        # Apply fades
        seg_audio = apply_fade(seg_audio, sr, FADE_DURATION_SEC, FADE_DURATION_SEC)

        # Compute RMS for velocity
        rms_val = rms_energy(seg_mono)
        rms_values.append(rms_val)

        # Pitch detection
        if instrument_type == "melodic":
            freq, confidence = detect_pitch_pyin(seg_mono, sr)
            if freq > 0:
                midi_note = hz_to_midi(freq)
                midi_note = max(0, min(127, midi_note))
            else:
                # Fallback: assign middle C if pitch not detected
                midi_note = 60
                logger.debug(
                    "No pitch detected for segment %d at %.3fs, defaulting to C4",
                    idx + 1,
                    start / sr,
                )
        else:
            # Percussive: assign sequentially starting from C2 (MIDI 36)
            midi_note = 36 + idx
            midi_note = min(midi_note, 127)

        midi_notes.append(midi_note)

        # Save sample WAV
        filename = f"sample_{idx + 1:03d}.wav"
        filepath = os.path.join(samples_dir, filename)
        sf.write(filepath, seg_audio, sr, subtype="FLOAT")

        sample_entries.append({
            "file": f"samples/{filename}",
            "root_note": midi_note,
            "start_sample": start,
            "end_sample": end,
        })

        logger.info(
            "Segment %d/%d: %.3fs-%.3fs | %s (MIDI %d) | RMS=%.4f",
            idx + 1,
            len(segments),
            start / sr,
            end / sr,
            midi_note_name(midi_note) if instrument_type == "melodic" else f"Pad {midi_note}",
            midi_note,
            rms_val,
        )

    # Compute velocities
    velocities = velocity_from_rms(rms_values)

    # Compute note zones
    if instrument_type == "melodic":
        zones = compute_note_zones(midi_notes)
    else:
        # For percussive: each pad gets a zone of exactly one note
        zones = [(note, note) for note in midi_notes]

    # Build final mapping
    samples_out = []
    for i, entry in enumerate(sample_entries):
        lo_note, hi_note = zones[i]
        vel = velocities[i]

        samples_out.append({
            "file": entry["file"],
            "root_note": entry["root_note"],
            "lo_note": lo_note,
            "hi_note": hi_note,
            "lo_vel": 1,
            "hi_vel": 127,
            "loop_start": -1,
            "loop_end": -1,
            "loop_mode": "none",
        })

    mapping = {
        "instrument": instrument_name,
        "sample_rate": sr,
        "samples": samples_out,
    }

    # Write mapping.json
    mapping_path = os.path.join(output_dir, "mapping.json")
    with open(mapping_path, "w", encoding="utf-8") as f:
        json.dump(mapping, f, indent=2)

    logger.info("Mapping written to: %s", mapping_path)
    logger.info(
        "Slicing complete: %d samples from '%s' (%s mode)",
        len(samples_out),
        instrument_name,
        instrument_type,
    )

    return mapping_path, len(samples_out)


def main() -> None:
    parser = argparse.ArgumentParser(
        description="StemForge - Note detection and audio slicing"
    )
    parser.add_argument(
        "--input", required=True, help="Path to input stem WAV file"
    )
    parser.add_argument(
        "--output", required=True, help="Output directory for samples and mapping"
    )
    parser.add_argument(
        "--type",
        choices=["melodic", "percussive"],
        default="melodic",
        help="Instrument type: melodic or percussive (default: melodic)",
    )
    parser.add_argument(
        "--min_duration",
        type=float,
        default=0.05,
        help="Minimum sample duration in seconds (default: 0.05)",
    )
    parser.add_argument(
        "--silence_threshold",
        type=float,
        default=-40.0,
        help="Silence threshold in dB (default: -40)",
    )
    args = parser.parse_args()

    try:
        mapping_path, num_samples = slice_audio(
            input_path=args.input,
            output_dir=args.output,
            instrument_type=args.type,
            min_duration=args.min_duration,
            silence_threshold_db=args.silence_threshold,
        )
        emit_json({
            "success": True,
            "mapping": mapping_path,
            "num_samples": num_samples,
        })
    except Exception as exc:
        logger.error("Slicing failed: %s", exc)
        logger.debug(traceback.format_exc())
        emit_json({"success": False, "error": str(exc)})
        sys.exit(1)


if __name__ == "__main__":
    main()
