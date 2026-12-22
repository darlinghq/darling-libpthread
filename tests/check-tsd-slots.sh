#!/usr/bin/env bash
# Two static TSD keys with the same slot overwrite each other, and a merge of
# Apple's keys with Darling's does not conflict when that happens.
# Usage: bash tests/check-tsd-slots.sh [tsd_private.h]
set -euo pipefail
header=${1:-$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)/private/pthread/tsd_private.h}
keys=$(sed -nE 's/^[[:space:]]*#[[:space:]]*define[[:space:]]+(__(PTK|TSD)_[A-Za-z0-9_]+)[[:space:]]+([^[:space:]]+).*/\3 \1/p' "$header")
odd=$(grep -vE '^[0-9]+ ' <<<"$keys" || true)
[[ -z $odd ]] || { echo "FAIL: not a plain decimal slot: $odd" >&2; exit 1; }
slots=$(sort -n <<<"$keys")
[[ $(wc -l <<<"$slots") -gt 50 ]] || { echo "FAIL: too few keys found in $header" >&2; exit 1; }
dups=$(awk '{n[$1] = n[$1] " " $2; c[$1]++} END {for (s in c) if (c[s] > 1) print "slot " s ":" n[s]}' <<<"$slots")
[[ -z $dups ]] || { echo "FAIL: $dups" >&2; exit 1; }
echo "PASS: $(wc -l <<<"$slots") keys, no shared slot"
