#!/usr/bin/env python3
"""
StemForge - Demucs Source Separation Script

Separates an audio file into 4 stems (vocals, bass, drums, other)
using the Demucs neural network model.

Usage:
    python separate.py --input <wav_path> --output <output_dir> [--model htdemucs_ft]

Output (stdout):
    {"success": true, "stems": {"vocals": "...", "bass": "...", "drums": "...", "other": "..."}}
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

import numpy as np
import soundfile as sf
import torch

logging.basicConfig(
    level=logging.INFO,
    format="[%(levelname)s] %(message)s",
    stream=sys.stderr,
)
logger = logging.getLogger("stemforge.separate")


def emit_json(data: dict) -> None:
    """Print a JSON object to stdout and flush."""
    print(json.dumps(data), flush=True)


def load_audio(path: str, target_sr: int = 44100) -> tuple[np.ndarray, int]:
    """
    Load an audio file and return (waveform, sample_rate).
    Resamples to target_sr if needed. Returns shape (channels, samples).
    """
    import librosa

    logger.info("Loading audio: %s", path)
    audio, sr = sf.read(path, dtype="float32", always_2d=True)
    # audio shape from soundfile: (samples, channels) -> transpose to (channels, samples)
    audio = audio.T

    if sr != target_sr:
        logger.info("Resampling from %d Hz to %d Hz", sr, target_sr)
        resampled_channels = []
        for ch in range(audio.shape[0]):
            resampled_channels.append(
                librosa.resample(audio[ch], orig_sr=sr, target_sr=target_sr)
            )
        audio = np.stack(resampled_channels, axis=0)
        sr = target_sr

    # Ensure stereo
    if audio.shape[0] == 1:
        logger.info("Converting mono to stereo")
        audio = np.concatenate([audio, audio], axis=0)
    elif audio.shape[0] > 2:
        logger.info("Downmixing %d channels to stereo", audio.shape[0])
        audio = audio[:2]

    logger.info(
        "Audio loaded: %d channels, %d samples, %.2f seconds",
        audio.shape[0],
        audio.shape[1],
        audio.shape[1] / sr,
    )
    return audio, sr


def separate(
    input_path: str,
    output_dir: str,
    model_name: str = "htdemucs_ft",
) -> dict:
    """
    Run Demucs separation and save stems as WAV files.

    Returns a dict of stem_name -> output file path.
    """
    from demucs.api import Separator

    input_path = os.path.abspath(input_path)
    output_dir = os.path.abspath(output_dir)

    if not os.path.isfile(input_path):
        raise FileNotFoundError(f"Input file not found: {input_path}")

    os.makedirs(output_dir, exist_ok=True)

    # Determine device
    if torch.cuda.is_available():
        device = "cuda"
        logger.info("Using CUDA device: %s", torch.cuda.get_device_name(0))
    else:
        device = "cpu"
        logger.info("Using CPU (no CUDA available)")

    # Load audio
    audio, sr = load_audio(input_path, target_sr=44100)

    # Create separator
    logger.info("Loading Demucs model: %s", model_name)
    separator = Separator(model=model_name, device=device)
    logger.info("Model loaded successfully")

    # Convert to torch tensor: shape (channels, samples)
    audio_tensor = torch.from_numpy(audio).float()

    # Run separation
    logger.info("Running separation...")
    origin, separated = separator.separate_tensor(audio_tensor)

    # Demucs returns stems keyed by source name
    # Standard stems: drums, bass, other, vocals
    stem_map = {
        "vocals": "vocals",
        "bass": "bass",
        "drums": "drums",
        "other": "other",
    }

    result_paths = {}

    for stem_name, demucs_key in stem_map.items():
        if demucs_key not in separated:
            logger.warning("Stem '%s' not found in model output, skipping", demucs_key)
            continue

        stem_audio = separated[demucs_key].cpu().numpy()  # (channels, samples)

        # Transpose to (samples, channels) for soundfile
        stem_audio = stem_audio.T

        # Clip to prevent distortion
        stem_audio = np.clip(stem_audio, -1.0, 1.0)

        out_path = os.path.join(output_dir, f"{stem_name}.wav")
        sf.write(out_path, stem_audio, sr, subtype="FLOAT")
        result_paths[stem_name] = out_path
        logger.info("Saved %s -> %s", stem_name, out_path)

    logger.info("Separation complete. %d stems saved.", len(result_paths))
    return result_paths


def main() -> None:
    parser = argparse.ArgumentParser(
        description="StemForge - Demucs source separation"
    )
    parser.add_argument(
        "--input", required=True, help="Path to input WAV file"
    )
    parser.add_argument(
        "--output", required=True, help="Output directory for stems"
    )
    parser.add_argument(
        "--model",
        default="htdemucs_ft",
        help="Demucs model name (default: htdemucs_ft)",
    )
    args = parser.parse_args()

    try:
        stems = separate(args.input, args.output, args.model)
        emit_json({"success": True, "stems": stems})
    except Exception as exc:
        logger.error("Separation failed: %s", exc)
        logger.debug(traceback.format_exc())
        emit_json({"success": False, "error": str(exc)})
        sys.exit(1)


if __name__ == "__main__":
    main()
