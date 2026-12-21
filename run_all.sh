#!/usr/bin/env bash
# Regenerates every capture in captures/. Run it from a workspace set up as the README describes.
set -u
cd "$(dirname "${BASH_SOURCE[0]}")"
exec tools/capture.sh
