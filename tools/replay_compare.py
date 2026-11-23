#!/usr/bin/env python3
"""Behaviour check of the native port: a scripted, deterministic run of a build, compared frame by frame with the recorded run of the
reference build.

    python tools/replay_compare.py record EXE REF.txt [frames]     run EXE and store its frame hashes as the reference
    python tools/replay_compare.py compare EXE REF.txt             run EXE with the same input, report the first frame that differs

A run: BATMAN_VIRTUALTIME=1 (time advances only with VSync, nothing sleeps: the same input always gives the same frames),
BATMAN_PRESS = start, then X every 40 pad updates (the tutorial hints need several presses), BATMAN_FRAMEHASH = FNV-1a of every presented
frame (platform/pc/src/graphics/gpu.c). The reference is the last build that still used the PS1 memory image (build/ref/batman_ref.exe, local, not in git).
Run from the repository root; needs your own game files in disc/. Set BATMAN_ARCH=x64 for an x64 executable.
"""
import os, subprocess, sys

FRAMES = 3000


def press(frames):
    return 'start@100-105,' + ','.join('cross@%d-%d' % (n, n + 4) for n in range(300, frames * 3, 40))


def run(exe, out, frames):
    toolchain = 'mingw64' if os.environ.get('BATMAN_ARCH') == 'x64' else 'mingw32'
    env = dict(os.environ, BATMAN_PRESS=press(frames), BATMAN_VIRTUALTIME='1', BATMAN_FRAMEHASH=out, BATMAN_QUIT=str(frames),
               PATH=f'C:/msys64/{toolchain}/bin' + os.pathsep + os.environ.get('PATH', ''))
    subprocess.run([os.path.abspath(exe)], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=900, check=True)
    with open(out) as hashes:
        got = hashes.read().splitlines()
    if len(got) != frames:
        raise SystemExit(f'{exe}: expected {frames} frames, got {len(got)}')
    return got


def main():
    if len(sys.argv) < 4 or sys.argv[1] not in ('record', 'compare'):
        raise SystemExit(__doc__)
    mode, exe, ref = sys.argv[1:4]
    if mode == 'record':
        frames = int(sys.argv[4]) if len(sys.argv) > 4 else FRAMES
        got = run(exe, ref, frames)
        print('recorded %d frames in %s' % (len(got), ref))
        return
    with open(ref) as hashes:
        want = hashes.read().splitlines()
    if not want:
        raise SystemExit(f'{ref}: reference has no frames')
    got = run(exe, ref + '.new', len(want))
    bad = [i for i, (expected, actual) in enumerate(zip(want, got)) if expected != actual]
    print('frames: reference %d, this build %d, different %d' % (len(want), len(got), len(bad)))
    if bad:
        print('first difference at frame %d (reference %s, now %s)' % (bad[0] + 1, want[bad[0]].split()[1], got[bad[0]].split()[1]))
        raise SystemExit(1)
    print('identical')


if __name__ == '__main__':
    main()
