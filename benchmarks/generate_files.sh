#!/usr/bin/env bash
set -euo pipefail
root="${1:-public}"
mkdir -p "$root"
dd if=/dev/zero of="$root/1kb.txt" bs=1024 count=1 status=none
dd if=/dev/zero of="$root/100kb.bin" bs=1024 count=100 status=none
dd if=/dev/zero of="$root/10mb.bin" bs=1048576 count=10 status=none
