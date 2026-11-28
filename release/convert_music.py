"""Decode the Pandora music through the installed Pinedra SDL2 mixer."""

import argparse
import ctypes
import os
import wave
from pathlib import Path


SAMPLE_RATE = 44100
SAMPLE_FORMAT = 0x8010  # AUDIO_S16LSB
CHANNELS = 2
SAMPLE_BYTES = 2
FRAME_BYTES = CHANNELS * SAMPLE_BYTES


class MixChunk(ctypes.Structure):
    _fields_ = [
        ("allocated", ctypes.c_int),
        ("samples", ctypes.c_void_p),
        ("length", ctypes.c_uint32),
        ("volume", ctypes.c_uint8),
    ]


def convert_music(directory, library):
    tracks = sorted(directory.glob("*.mp3"))
    if len(tracks) != 3:
        raise RuntimeError(f"expected three MP3 tracks, found {len(tracks)}")

    os.environ["SDL_AUDIODRIVER"] = "dummy"
    sdl = ctypes.CDLL(str(library / "libSDL2-2.0.so.0"), mode=ctypes.RTLD_GLOBAL)
    mixer = ctypes.CDLL(str(library / "libSDL2_mixer-2.0.so.0"))
    sdl.SDL_GetError.argtypes = ()
    sdl.SDL_GetError.restype = ctypes.c_char_p
    sdl.SDL_Quit.argtypes = ()
    sdl.SDL_Quit.restype = None
    mixer.Mix_OpenAudio.argtypes = (
        ctypes.c_int, ctypes.c_uint16, ctypes.c_int, ctypes.c_int,
    )
    mixer.Mix_OpenAudio.restype = ctypes.c_int
    mixer.Mix_QuerySpec.argtypes = (
        ctypes.POINTER(ctypes.c_int), ctypes.POINTER(ctypes.c_uint16),
        ctypes.POINTER(ctypes.c_int),
    )
    mixer.Mix_QuerySpec.restype = ctypes.c_int
    mixer.Mix_LoadWAV.argtypes = (ctypes.c_char_p,)
    mixer.Mix_LoadWAV.restype = ctypes.POINTER(MixChunk)
    mixer.Mix_FreeChunk.argtypes = (ctypes.POINTER(MixChunk),)
    mixer.Mix_FreeChunk.restype = None
    mixer.Mix_CloseAudio.argtypes = ()
    mixer.Mix_CloseAudio.restype = None

    try:
        if mixer.Mix_OpenAudio(SAMPLE_RATE, SAMPLE_FORMAT, CHANNELS, 1024) < 0:
            raise RuntimeError(sdl.SDL_GetError().decode(errors="replace"))
        try:
            rate = ctypes.c_int()
            sample_format = ctypes.c_uint16()
            channels = ctypes.c_int()
            if (not mixer.Mix_QuerySpec(rate, sample_format, channels)
                    or (rate.value, sample_format.value, channels.value)
                    != (SAMPLE_RATE, SAMPLE_FORMAT, CHANNELS)):
                raise RuntimeError("Pinedra's decoder did not provide 44.1 kHz stereo PCM")

            for track in tracks:
                print(f"Decoding {track.name}", flush=True)
                chunk = mixer.Mix_LoadWAV(os.fsencode(track))
                if not chunk:
                    error = sdl.SDL_GetError().decode(errors="replace")
                    raise RuntimeError(f"{track.name}: {error}")
                try:
                    samples = chunk.contents
                    if not samples.samples or not samples.length or samples.length % FRAME_BYTES:
                        raise RuntimeError(f"{track.name}: invalid PCM sample buffer")
                    with wave.open(str(track.with_suffix(".mp3.wav")), "wb") as output:
                        output.setparams((CHANNELS, SAMPLE_BYTES, SAMPLE_RATE,
                                          samples.length // FRAME_BYTES, "NONE", "not compressed"))
                        block = 1 << 20
                        for offset in range(0, samples.length, block):
                            size = min(block, samples.length - offset)
                            output.writeframesraw(ctypes.string_at(samples.samples + offset, size))
                finally:
                    mixer.Mix_FreeChunk(chunk)
        finally:
            mixer.Mix_CloseAudio()
    finally:
        sdl.SDL_Quit()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path, help="directory containing the three MP3 tracks")
    parser.add_argument("--pinedra-lib", type=Path, default=Path("/media/fat/pinedra/lib"))
    args = parser.parse_args()
    try:
        convert_music(args.directory, args.pinedra_lib.resolve())
    except (OSError, RuntimeError) as error:
        parser.exit(1, f"Music conversion failed: {error}\n")
