#!/usr/bin/env bash
# One-key entry for S4 host unit tests (gcc C11 + pthread, no third-party deps).
set -euo pipefail
cd "$(dirname "$0")"
make run
