#!/bin/sh
# Whole-process wall time/RSS plus solver CPU time. Verify outside timed runs.
set -eu
binary=$1
preset=$2
repeats=$3
epochs=$4
seed=$5
selection=${6:-all}
case "$selection" in
    all) modes='categorical indexed family reference' ;;
    fast) modes='indexed family reference' ;;
    *) echo "invalid solver selection" >&2; exit 1 ;;
esac
case "$repeats" in
    ''|*[!0-9]*) echo "invalid repetition count" >&2; exit 1 ;;
esac
[ "$repeats" -ge 1 ] && [ "$repeats" -le 100 ]
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
header=mode,size,seed,epochs,vertices,edges,agents,destinations,init_cpu_s,epochs_cpu_s,native_peak_bytes,native_allocations,fixedpoint_passes,completed,checksum,wall_s,peak_rss_kib
verified_indexed=$("$binary" verify-indexed "$preset" "$epochs" "$seed")
expected=$(printf '%s\n' "$verified_indexed" | cut -d, -f15)
verified_family=$("$binary" verify-family "$preset" "$epochs" "$seed")
[ "$(printf '%s\n' "$verified_family" | cut -d, -f15)" = "$expected" ] ||
    { echo "family verification checksum mismatch" >&2; exit 1; }
printf 'verified: %s\n' "$verified_indexed" "$verified_family" >&2
if [ "$selection" = all ]; then
    verified=$("$binary" verify "$preset" "$epochs" "$seed")
    [ "$(printf '%s\n' "$verified" | cut -d, -f15)" = "$expected" ] ||
        { echo "categorical verification checksum mismatch" >&2; exit 1; }
    printf 'verified: %s\n' "$verified" >&2
fi
printf '%s\n' "$header"
for mode in $modes; do
    i=0
    while [ "$i" -lt "$repeats" ]; do
        row=$(/usr/bin/time -f '%e,%M' -o "$tmp/time" "$binary" "$mode" "$preset" "$epochs" "$seed")
        actual=$(printf '%s\n' "$row" | cut -d, -f15)
        [ "$actual" = "$expected" ] || { echo "checksum mismatch" >&2; exit 1; }
        printf '%s,%s\n' "$row" "$(cat "$tmp/time")" | tee -a "$tmp/$mode"
        i=$((i + 1))
    done
    # Medians of epoch CPU time, whole-process wall time and peak RSS.
    for field in 10 16 17; do
        cut -d, -f"$field" "$tmp/$mode" | sort -n |
            awk -v mode="$mode" -v field="$field" '{
                a[NR]=$1
            } END {
                mid=int((NR+1)/2)
                median=NR%2 ? a[mid] : (a[mid]+a[mid+1])/2
                printf "%s median CSV field %d: %.6f\n", mode, field, median
            }' >&2
    done
done
