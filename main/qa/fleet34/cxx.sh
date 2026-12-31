#!/bin/zsh
set -eu
cd "${0:h}/../.."
grep -E '^(zsh melee|clang)' compile.sh | zsh -e
