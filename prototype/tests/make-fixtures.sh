#!/usr/bin/env bash
# Converts ../test-audio/*.flac into WAV fixtures for the Node tests (WAVs are git-ignored).
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$here/fixtures"
for f in my_vocal reference reference_samevoice; do
  ffmpeg -loglevel error -y -i "$here/../../test-audio/$f.flac" -c:a pcm_f32le "$here/fixtures/$f.wav"
done
echo "fixtures written to $here/fixtures"
