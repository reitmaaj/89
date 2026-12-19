#!/bin/bash
# A failed or partial refresh never authorizes scanning or publishes a cache.
set -euo pipefail
db=$1
max_age=${2:-86400}
for attempt in 1 2; do
    status=0
    # Prefer the official API only when the trusted prewarm has a key.
    # A missing key retains the mirror-only behavior. Do not expose keys in argv.
    source=json-mirror
    if [[ "$attempt" -eq 1 && -n "${NVD_API_KEY:-}" ]]; then
        source=api2
    fi
    echo "Advisory refresh attempt $attempt using $source"
    if [[ "$source" == api2 ]]; then
        timeout --signal=TERM --kill-after=30s 50m cve-bin-tool --update now --nvd api2 || status=$?
    else
        env -u NVD_API_KEY -u nvd_api_key timeout --signal=TERM --kill-after=30s 50m cve-bin-tool --update now --nvd json-mirror || status=$?
    fi
    # Pinned 3.4 returns InsufficientArgs after completing initialization.
    if [[ "$status" -eq 24 ]] && python3 scripts/ci/verify_advisory_db.py "$db" --max-age "$max_age"; then
        exit 0
    fi
    echo "::warning::Advisory refresh attempt $attempt failed (tool exit $status)"
    if [[ "$attempt" -eq 1 ]]; then
        sleep 15
    fi
done
echo "::error::Unable to prepare a fresh verified advisory database"
exit 1
