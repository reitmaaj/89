#!/bin/bash
# A failed or partial refresh never authorizes scanning or publishes a cache.
set -euo pipefail
db=$1
for attempt in 1 2; do
    status=0
    timeout --signal=TERM --kill-after=30s 50m cve-bin-tool --update now --nvd json-mirror || status=$?
    # Pinned 3.4 returns InsufficientArgs after completing initialization.
    if [[ "$status" -eq 24 ]] && python3 scripts/ci/verify_advisory_db.py "$db"; then
        exit 0
    fi
    echo "::warning::Advisory refresh attempt $attempt failed (tool exit $status)"
    if [[ "$attempt" -eq 1 ]]; then
        sleep 15
    fi
done
echo "::error::Unable to prepare a fresh verified advisory database"
exit 1
