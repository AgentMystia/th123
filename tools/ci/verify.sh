#!/usr/bin/env bash
# Local counterpart of .github/workflows/ci.yml, without publishing artifacts.
set -euo pipefail
export PYTHON=python3

bash -n tools/ci/setup_toolchain.sh
if [[ -d "$TH123_ORIGINAL/full" ]]; then
    make check-inputs
else
    python3 tools/check_inputs.py --tools-only
fi
make test-tools check-progress-chart
make test-resources
python3 tools/import_layout.py --snapshot
python3 tools/check_directx.py --snapshot
make compile
make check-records SDK=0
make preview
make test-cpp
(
    cd build/sp1/preview
    test -s README.txt
    test -s th123.exe
    sha256sum --check SHA256SUMS
)

if [[ ! -e "$TH123_ORIGINAL/th123.exe" && ! -L "$TH123_ORIGINAL/th123.exe" ]]; then
    echo 'No orig/th123.exe. Verified snapshot and LINK only.'
    exit 0
fi

# report also performs the full match. Recompute the two inputs to the
# already checked charts without replacing files in the checkout.
make report
make check-link SDK=1
make check-resources check-imports check-directx
python3 tools/progress.py build/match-sp1.json /tmp/progress.md --snapshot /tmp/verified.json
cmp docs/progress.md /tmp/progress.md
cmp config/verified.json /tmp/verified.json
echo 'Verified against the pinned original. Progress and snapshot reproduced.'
