#!/bin/sh
# Use already installed, explicitly named packages on ordinary PR runners.
# Full/scheduled/merge/release runs retain fresh package installation.
set -eu
if [ "${GITHUB_EVENT_NAME:-}" = pull_request ]; then
    missing=0
    for package do
        status=$(dpkg-query -W -f='${Status}' "$package" 2>/dev/null) || status=
        if [ "$status" != "install ok installed" ]; then
            missing=1
        fi
    done
    if [ "$missing" -eq 0 ]; then
        printf '%s\n' 'Using installed runner packages:'
        dpkg-query -W "$@"
        exit 0
    fi
fi
sudo apt-get -o Acquire::Retries=3 update
sudo apt-get -o Acquire::Retries=3 install -y "$@"
dpkg-query -W "$@"
