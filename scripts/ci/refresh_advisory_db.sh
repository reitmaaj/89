#!/bin/bash
# Keep only raw NVD mirror downloads between attempts. Every other feed and
# the database are rebuilt, so an interrupted update cannot yield a valid DB.
set -euo pipefail
db=$1
max_age=${2:-86400}
budget=${ADVISORY_REFRESH_SECONDS:-600}
[[ "$budget" =~ ^[0-9]+$ && "$budget" -ge 30 && "$budget" -le 780 ]] || exit 2
dir=$(dirname "$db")
[[ "$(basename "$dir")" == cve-bin-tool && "$(basename "$db")" == cve.db ]] || exit 2
mkdir -p "$dir"
# The upstream scanner can restore a backup DB automatically; no old DB may
# become the basis of a cold verification. Only upstream-checked NVD gzip
# files survive. Restrict cleanup to the designated scanner cache.
clean() {
    find "$dir" -mindepth 1 -maxdepth 1 ! -name 'nvdcve-1.1-*.json.gz' -exec rm -rf -- {} +
    rm -rf -- "$dir-backup"
}
deadline=$((SECONDS + budget))
for attempt in 1 2; do
    clean
    remaining=$((deadline - SECONDS))
    if [[ "$remaining" -lt 15 ]]; then break; fi
    status=0
    source=json-mirror
    if [[ "$attempt" -eq 2 && -n "${NVD_API_KEY:-}" ]]; then
        source=api2
    fi
    echo "Advisory refresh attempt $attempt using $source (remaining ${remaining}s)"
    # Unlike 'now', 'latest' forces a refresh without deleting NVD gzip files.
    # Since no DB or cached non-NVD feed remains, every mandatory feed is
    # fetched fresh; the NVD downloader validates previously fetched files.
    if [[ "$source" == api2 ]]; then
        timeout --signal=TERM --kill-after=5s "${remaining}s" cve-bin-tool --update latest --disable-version-check --nvd api2 || status=$?
    else
        env -u NVD_API_KEY -u nvd_api_key timeout --signal=TERM --kill-after=5s "${remaining}s" cve-bin-tool --update latest --disable-version-check --nvd json-mirror || status=$?
    fi
    if [[ "$status" -eq 24 ]] && python3 scripts/ci/verify_advisory_db.py "$db" --max-age "$max_age"; then
        exit 0
    fi
    echo "::warning::Advisory refresh attempt $attempt failed (tool exit $status)"
    if [[ "$attempt" -eq 1 && "$((deadline - SECONDS))" -gt 20 ]]; then sleep 5; fi
done
clean
echo "::error::Unable to prepare a fresh verified advisory database"
exit 1
