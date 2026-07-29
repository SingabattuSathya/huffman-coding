#!/usr/bin/env bash
# Builds the project (if needed) and runs the benchmark on a representative set
# of files. Run from the repository root:  ./benchmarks/run_benchmarks.sh
set -e

root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"

# Build if the benchmark binary isn't there yet.
if [ ! -x build/benchmark ]; then
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
fi

# Generate a couple of synthetic files alongside the real ones.
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
head -c 4000 /dev/urandom > "$tmp/random.bin"                 # incompressible
yes "the quick brown fox " | head -c 20000 > "$tmp/text.txt"  # repetitive text

./build/benchmark \
    Readme.md \
    BUILD_STEPS.md \
    "$tmp/text.txt" \
    "$tmp/random.bin"
