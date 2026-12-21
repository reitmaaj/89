#!/bin/sh
# On PRs use already installed, explicitly named packages. Full runs refresh.
set -eu
[ "$#" -gt 0 ] || exit 2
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

# All packages requested by this harness are Ubuntu archive packages. The
# hosted runner also registers unrelated external repositories; their failures
# must not break Ubuntu package installation. Do not edit system configuration.
apt() {
    if [ -r /etc/apt/sources.list.d/ubuntu.sources ]; then
        sudo timeout 150s apt-get -o Acquire::Retries=2 \
            -o Acquire::http::Timeout=15 -o Acquire::https::Timeout=15 \
            -o Dir::Etc::sourcelist=/etc/apt/sources.list.d/ubuntu.sources \
            -o Dir::Etc::sourceparts=- "$@"
    else
        sudo timeout 150s apt-get -o Acquire::Retries=2 \
            -o Acquire::http::Timeout=15 -o Acquire::https::Timeout=15 "$@"
    fi
}
retry_apt() {
    apt "$@" || { sleep 5; apt "$@"; }
}
retry_apt -o APT::Update::Error-Mode=any update
retry_apt install -y "$@"
dpkg-query -W "$@"
