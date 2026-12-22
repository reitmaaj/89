#!/bin/sh
# Use installed runner packages on PRs; full events still refresh all requested packages.
set -eu
[ "$#" -gt 0 ] || exit 2
source_file=/etc/apt/sources.list.d/ubuntu.sources
fallback_file=
trap 'if [ -n "$fallback_file" ]; then rm -f -- "$fallback_file"; fi' 0

installed() {
    status=$(dpkg-query -W -f='${Status}' "$1" 2>/dev/null) || status=
    [ "$status" = "install ok installed" ]
}

# Use only the Ubuntu archive configuration where available. On a network
# failure, switch to the official archive using the existing signed-by,
# suites and components fields, without editing the host configuration.
alternate_archive() {
    if [ -r /etc/apt/sources.list.d/ubuntu.sources ] &&
       [ "$(dpkg --print-architecture)" = amd64 ]; then
        fallback_file=$(mktemp --suffix=.sources)
        sed 's|^URIs:.*$|URIs: https://archive.ubuntu.com/ubuntu|' \
            /etc/apt/sources.list.d/ubuntu.sources > "$fallback_file"
        chmod 644 "$fallback_file"
        source_file=$fallback_file
        printf '%s\n' 'Retrying against the official Ubuntu archive'
    fi
}

apt() {
    seconds=$1
    shift
    if [ -r "$source_file" ]; then
        sudo timeout --kill-after=5s "${seconds}s" apt-get -o Acquire::Retries=1 \
            -o Acquire::http::Timeout=15 -o Acquire::https::Timeout=15 \
            -o Dir::Etc::sourcelist="$source_file" \
            -o Dir::Etc::sourceparts=- "$@"
    else
        sudo timeout --kill-after=5s "${seconds}s" apt-get -o Acquire::Retries=1 \
            -o Acquire::http::Timeout=15 -o Acquire::https::Timeout=15 "$@"
    fi
}

refresh_and_download() {
    apt 90 -o APT::Update::Error-Mode=any update &&
        apt 180 install --download-only -y "$@"
}

download_and_install() {
    # Never begin dpkg configuration until every required archive was fetched.
    # Refresh the signed indexes before acquiring any missing packages.
    if ! refresh_and_download "$@"; then
        alternate_archive
        sleep 5
        refresh_and_download "$@"
    fi
    apt 180 install --no-download -y "$@"
}

pr_missing_only() {
    # The for-list is evaluated before the loop; rebuild positional parameters
    # with only missing packages, without eval, word splitting or globbing.
    first=1
    for package do
        if [ "$first" -eq 1 ]; then set --; first=0; fi
        if ! installed "$package"; then set -- "$@" "$package"; fi
    done
    if [ "$#" -eq 0 ]; then
        printf '%s\n' 'Using installed runner packages'
    else
        download_and_install "$@"
    fi
}

if [ "${GITHUB_EVENT_NAME:-}" = pull_request ]; then
    pr_missing_only "$@"
else
    download_and_install "$@"
fi
# Check the original complete package inventory, not just newly installed ones.
for package do
    installed "$package" || { printf '%s\n' "Missing required package: $package" >&2; exit 1; }
done
dpkg-query -W "$@"
