#!/bin/bash
# Test an already pulled/built image against the current hosted runner.
# Both builds receive independent clean copies of precisely the tracked tree.
set -euo pipefail
image=$1 library=$2 compiler=$3 standard=$4 mode=$5
root=$(git rev-parse --show-toplevel)
cd "$root"
case "$library" in
    libcat89|libdatalog89|libdlq89|libdlx89|libjson89|libmcmc89|libpmr89|libre89|librepl89|libstring89|libunicode89) ;;
    *) exit 2 ;;
esac
case "$compiler" in gcc|clang) ;; *) exit 2 ;; esac
case "$standard" in c89|c23) ;; *) exit 2 ;; esac
case "$mode" in debug|release|sanitize) ;; *) exit 2 ;; esac
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir "$work/host" "$work/container"
git archive HEAD | tar -xf - -C "$work/host"
git archive HEAD | tar -xf - -C "$work/container"
out="$root/ci-equivalence-results/$library-$compiler-$standard-$mode"
mkdir -p "$out"
host_status=0
container_status=0
(cd "$work/host" && CI_USE_CCACHE=0 bash scripts/ci/build.sh "$library" "$compiler" "$standard" "$mode") >"$out/host.log" 2>&1 || host_status=$?
# No host credentials/socket, no outbound network, no privilege escalation.
docker run --rm --network none --cap-drop ALL --security-opt no-new-privileges     --user "$(id -u):$(id -g)" -e HOME=/tmp -e CI_USE_CCACHE=0     --mount "type=bind,source=$work/container,target=/work" -w /work     "$image" bash scripts/ci/build.sh "$library" "$compiler" "$standard" "$mode"     >"$out/container.log" 2>&1 || container_status=$?
printf 'host=%s container=%s\n' "$host_status" "$container_status" | tee "$out/status.txt"
for side in host container; do
    db="$work/$side/.ci-results/$library/compile_commands.json"
    if [[ -f "$db" ]]; then
        cp "$db" "$out/$side-commands.json"
    fi
done
if [[ "$host_status" -ne 0 || "$container_status" -ne 0 ]]; then
    tail -n 40 "$out/host.log" "$out/container.log"
    exit 1
fi
printf '%s\n' "$work/host" > "$out/host-root.txt"
python3 scripts/ci/compare_compile_inventory.py "$out/host-commands.json" "$work/host"     "$out/container-commands.json" /work | tee "$out/inventory.txt"
