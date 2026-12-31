#!/usr/bin/env bash
# E2: two independent cold builds of one commit, then compare A, B and the
# current candidate.  The generators never see orig/ or any shared build tree.
#
#   tools/cold_build.sh [COMMIT] [OUTDIR]
#
# COMMIT defaults to HEAD (the tree is exported with git archive, so uncommitted
# changes are not part of the builds).  OUTDIR defaults to build/repro/<commit>-<time>.
# Only build/resources/th123.ico is copied in as a whitelisted input after its
# SHA-256 is checked; the image supplies the toolchain and the declared metadata.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
commit="${1:-HEAD}"
short="$(git -C "$root" rev-parse --short "$commit")"
full="$(git -C "$root" rev-parse "$commit")"
out="${2:-$root/build/repro/$short-$(date +%Y%m%d-%H%M%S)}"
case "$out" in /*) ;; *) out="$root/$out" ;; esac
mkdir -p "$(dirname "$out")"
out="$(cd "$(dirname "$out")" && pwd -P)/$(basename "$out")"
image=localhost/th123-ci:local
icon="$root/build/resources/th123.ico"
icon_sha256=26b0f069f760b9c599e2ea48f56720ed01332736ab84e04398317c212f876073

podman image exists "$image" || "$root/ci" build
[[ -f "$icon" ]] || { echo "missing $icon (run: ./ci make icon)" >&2; exit 2; }
echo "$icon_sha256  $icon" | sha256sum --check --quiet
[[ ! -e "$out" ]] || { echo "$out already exists; pass a new OUTDIR" >&2; exit 2; }
mkdir -p "$out/src" "$out/A/resources" "$out/B/resources"
git -C "$root" archive "$full" | tar -x -C "$out/src"
# The read-only export must already contain the mount point of the output directory.
mkdir -p "$out/src/build"
for side in A B; do
  cp "$icon" "$out/$side/resources/th123.ico"
done

image_id="$(podman image inspect --format '{{.Id}}' "$image")"
{
  echo "commit $full"
  echo "image $image_id"
  echo "icon sha256 $icon_sha256 (build/resources/th123.ico, copied into each output directory)"
  echo "generator mounts: <export>:/workspace/th123:ro, <out>/<side>:/workspace/th123/build:rw; no orig/, network=none"
} > "$out/inputs.txt"

for side in A B; do
  start=$(date +%s)
  podman run --rm --init --network=none --pull=never \
    -v "$out/src:/workspace/th123:ro" -v "$out/$side:/workspace/th123/build:rw" \
    "$image" bash -euc '
      export PYTHON=python3
      start=$(date +%s)
      make compile > build/compile.log 2>&1
      python3 tools/candidate.py --compiler sp1 --icon build/resources/th123.ico > build/candidate.log 2>&1
      echo "objects $(find build/sp1 -name "*.obj" | wc -l) seconds $(( $(date +%s) - start ))" > build/build-time.txt
      cat build/build-time.txt
    ' > "$out/$side/run.log" 2>&1 < /dev/null
  echo "$side: $(cat "$out/$side/build-time.txt") wall $(( $(date +%s) - start )) s"
  test -f "$out/$side/sp1/th123.exe"
done

{
  for side in A B; do
    printf '%s  %s\n' "$(sha256sum "$out/$side/sp1/th123.exe" | cut -d' ' -f1)" "$side"
  done
  if [[ -f "$root/build/sp1/th123.exe" ]]; then
    printf '%s  %s\n' "$(sha256sum "$root/build/sp1/th123.exe" | cut -d' ' -f1)" "current build/sp1/th123.exe"
  fi
  if cmp -s "$out/A/sp1/th123.exe" "$out/B/sp1/th123.exe"; then
    echo "A == B: identical"
  else
    echo "A != B: DIFFERENT"
  fi
  if [[ -f "$root/build/sp1/th123.exe" ]]; then
    if cmp -s "$out/A/sp1/th123.exe" "$root/build/sp1/th123.exe"; then
      echo "A == current candidate"
    else
      echo "A != current candidate (different commit or uncommitted changes)"
    fi
  fi
} | tee "$out/summary.txt"
