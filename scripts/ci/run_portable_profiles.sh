#!/bin/bash
# All three modes run independently. A failed or missing mode fails the shard.
set -uo pipefail
lib=$1 compiler=$2 standard=$3
out=$(realpath -m "$4")
root=$(git rev-parse --show-toplevel) || exit 1
revision=$(git -C "$root" rev-parse HEAD) || exit 1
mkdir -p "$out" || exit 1
temp=$(mktemp -d) || exit 1
work="$temp/tree"
cleanup() {
    if [[ -e "$work/.git" ]]; then
        git -C "$root" worktree remove --force "$work" || return 1
    fi
    rm -rf "$temp"
}
trap 'cleanup || true' EXIT
failed=0
for mode in debug release sanitize; do
    dest="$out/$mode"
    mkdir -p "$dest" || exit 1
    echo "::group::$lib $compiler $standard $mode"
    if ! git -C "$root" worktree add --detach "$work" "$revision"; then
        printf '%s\n' infrastructure-failure > "$dest/status.txt"
        failed=1
        echo "::endgroup::"
        continue
    fi
    profile="$compiler/$standard/$mode"
    # Observations are diagnostic only. Their absence cannot authorize reuse.
    (cd "$work" && python3 scripts/ci/validation_receipt.py capture "$lib" "$profile" "$dest/validation-observation.json") ||
        echo "::warning::Could not capture validation observation for $profile"
    status=0
    (cd "$work" && python3 scripts/ci/capture.py "$dest/build" bash scripts/ci/build.sh "$lib" "$compiler" "$standard" "$mode") || status=$?
    printf '%s\n' "$status" > "$dest/status.txt" || exit 1
    if [[ -f "$dest/validation-observation.json" ]]; then
        outcome=success
        if [[ "$status" -ne 0 ]]; then outcome=failure; fi
        (cd "$work" && python3 scripts/ci/validation_receipt.py finish "$dest/validation-observation.json" "$outcome") ||
            echo "::warning::Could not finish validation observation for $profile"
    fi
    if [[ -d "$work/.ci-results/$lib" ]]; then
        cp -a "$work/.ci-results/$lib" "$dest/diagnostics" || failed=1
    fi
    if [[ "$status" -ne 0 ]]; then failed=1; fi
    if ! git -C "$root" worktree remove --force "$work"; then
        failed=1
        echo "::error::Failed to remove the completed mode worktree"
        exit 1
    fi
    echo "::endgroup::"
done
for mode in debug release sanitize; do
    [[ -f "$out/$mode/status.txt" && "$(cat "$out/$mode/status.txt")" == 0 ]] || failed=1
done
exit "$failed"
