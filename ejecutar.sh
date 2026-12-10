#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
exec "${QEMU:-qemu-system-i386}" -m 64M -kernel build/mistios.elf -serial stdio -no-reboot
