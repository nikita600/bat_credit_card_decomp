#!/bin/sh
# Run splat for the main EXE and every overlay.
# Needs the venv: python -m venv .venv && .venv/Scripts/pip install "splat64[mips]"
# If you change segment layout, delete the old asm/<module> and assets/<module> folders first.
set -e
cd "$(dirname "$0")/.."
PY=.venv/Scripts/python
[ -x "$PY" ] || PY=.venv/bin/python
mkdir -p build
for m in main ovl1 ovl2 ovl3 ovl4 ovl5 ovl6; do
  echo "== $m"
  "$PY" -m splat split config/$m.yaml 2>&1 | grep -v 'it/s' | grep -v 'overlaps\|^$\|WARNING: The user declared' || true
done
