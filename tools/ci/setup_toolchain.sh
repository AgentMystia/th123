#!/usr/bin/env bash
# Provision TH123_DEV with pinned VC6, VC2005 (RTM + SP1), PlatformSDK, DirectX SDK
# (April 2007), Wine wrapper scripts, and a win32 Wine prefix.
#
# Usage: TH123_DEV=/path/to/th123-dev ./tools/ci/setup_toolchain.sh
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
DEV="${TH123_DEV:-$(dirname "$REPO_ROOT")/th123-dev}"
TOOLS="$DEV/tools"
PYTHON="${PYTHON:-python3}"

VC6_COMMIT="93d5bbe2582aa5b78a3a8dddd9498530fdd74061"
VC6_URL="https://codeload.github.com/isledecomp/MSVC600-8168/tar.gz/$VC6_COMMIT"
VC6_SHA256="66d40f2e305a20913d036760d2eb6aef5ed370b9833d4a0063f171a8557417e6"
SP1_URL="https://github.com/Drahsid/ffxiv_msvc8.0sp1/archive/0d6f444cfc120e4e62a092726844fa310c74b1bc.tar.gz"
RTM_URL="https://github.com/widberg/msvc8.0/archive/d6c4aa208c8345c78a9f68ba6ef911ee94c6a6e1.tar.gz"
RTM_PDB_URL="https://github.com/widberg/msvc8.0/archive/52c8293f8b8d6441c594cf096542290c17a4d70e.tar.gz"
SP1_KB_URL="https://archive.org/download/vs80sp1-all-langs/SP1/vs80sp1-kb926601-x86-enu_d4b5c73253a7a4f5b4b389f41b94fea4a7247b57.exe"
SP1_KB_SHA256="630326d616d3e79bb336a15621982ee4f5b6d3a7857a24de72110279f732976f"
DXSDK_URL="https://archive.org/download/dxsdk_apr2007/dxsdk_apr2007.exe"
DXSDK_SHA256="67517a34bfe14a08e8fe1bb66765646657db77478a1f9af5fceb9d1e9dfe3465"

D3DX_CAB_URL="https://raw.githubusercontent.com/sigmaco/dxsdk/ccc17d33963d9347b05635c784048355d5dfed2b/Redist/APR2007_d3dx9_33_x86.cab"
D3DX_CAB_SHA256="9a7e65d97910b2038bb01a640a86c2ebf62ab7b36a50f349e71ec901b206f0ee"
D3DX_DLL_SHA256="c6b7b2ad7742dde5dd8d1a35fdc1c185e586e551ad9c74d3fb21759cd8ca4da8"

verify_sha256() {
    local file="$1"
    local expected="$2"
    echo "$expected  $file" | sha256sum -c -
}

download() {
    local url="$1"
    local out="$2"
    curl -fSL --retry 5 --retry-delay 5 --retry-connrefused -o "$out" "$url"
}

find_wineserver() {
    if command -v wineserver >/dev/null 2>&1; then
        command -v wineserver
        return
    fi
    local candidate
    for candidate in /usr/lib/wine/wineserver /usr/lib/wine/wineserver64 /usr/lib/wine/wineserver32; do
        if [[ -x "$candidate" ]]; then
            echo "$candidate"
            return
        fi
    done
}

provision_tools() {
    local tmp
    tmp="$(mktemp -d)"
    trap 'rm -rf "$tmp"' RETURN

    echo "Downloading MSVC8 SP1 (Drahsid/ffxiv_msvc8.0sp1 @ 0d6f444)..."
    download "$SP1_URL" "$tmp/sp1.tar.gz"
    mkdir -p "$tmp/sp1"
    tar -xzf "$tmp/sp1.tar.gz" -C "$tmp/sp1" --strip-components=1

    mkdir -p "$TOOLS/msvc8-sp1"
    rm -rf "$TOOLS/msvc8-sp1/bin" "$TOOLS/msvc8-sp1/include"
    cp -a "$tmp/sp1/bin" "$TOOLS/msvc8-sp1/bin"
    cp -a "$tmp/sp1/include" "$TOOLS/msvc8-sp1/include"

    echo "Downloading MSVC8 RTM (widberg/msvc8.0 @ d6c4aa2 + PDB helpers @ 52c8293)..."
    download "$RTM_URL" "$tmp/rtm.tar.gz"
    download "$RTM_PDB_URL" "$tmp/rtm_pdb.tar.gz"
    mkdir -p "$tmp/rtm" "$tmp/rtm_pdb"
    tar -xzf "$tmp/rtm.tar.gz" -C "$tmp/rtm" --strip-components=1
    tar -xzf "$tmp/rtm_pdb.tar.gz" -C "$tmp/rtm_pdb" --strip-components=1

    mkdir -p "$TOOLS/msvc8-rtm/PlatformSDK"
    rm -rf "$TOOLS/msvc8-rtm/bin" "$TOOLS/msvc8-rtm/include" "$TOOLS/msvc8-rtm/lib" \
        "$TOOLS/msvc8-rtm/PlatformSDK/Include" "$TOOLS/msvc8-rtm/PlatformSDK/Lib"
    cp -a "$tmp/rtm/bin" "$TOOLS/msvc8-rtm/bin"
    cp -a "$tmp/rtm_pdb/bin/msobj80.dll" "$tmp/rtm_pdb/bin/mspdbcore.dll" \
        "$tmp/rtm_pdb/bin/mspdbsrv.exe" "$TOOLS/msvc8-rtm/bin/"
    cp -a "$tmp/rtm/include" "$TOOLS/msvc8-rtm/include"
    cp -a "$tmp/rtm/lib" "$TOOLS/msvc8-rtm/lib"
    cp -a "$tmp/rtm/PlatformSDK/Include" "$TOOLS/msvc8-rtm/PlatformSDK/Include"
    cp -a "$tmp/rtm/PlatformSDK/Lib" "$TOOLS/msvc8-rtm/PlatformSDK/Lib"

    echo "Downloading VS2005 SP1 KB926601 for SP1 CRT static libraries..."
    download "$SP1_KB_URL" "$tmp/vs80sp1-kb926601-x86-enu.exe"
    verify_sha256 "$tmp/vs80sp1-kb926601-x86-enu.exe" "$SP1_KB_SHA256"

    mkdir -p "$tmp/kb" "$tmp/cab"
    7z e -y -o"$tmp/kb" "$tmp/vs80sp1-kb926601-x86-enu.exe" VS80sp1-KB926601-X86-ENU.msp >/dev/null
    7z e -y -o"$tmp/kb" "$tmp/kb/VS80sp1-KB926601-X86-ENU.msp" PCW_CAB_VS_10260 >/dev/null
    cabextract -q -d "$tmp/cab" -F 'FL_*_____X86.3643236F_FC70_11D3_A536_0090278A1BB8' "$tmp/kb/PCW_CAB_VS_10260"

    rm -rf "$TOOLS/msvc8-sp1-libs"
    cp -a "$TOOLS/msvc8-rtm/lib" "$TOOLS/msvc8-sp1-libs"
    local replaced=0
    for f in "$TOOLS/msvc8-sp1-libs"/*; do
        local name stem ext cab_file
        name="$(basename "$f")"
        stem="${name%.*}"
        ext="${name##*.}"
        cab_file="$tmp/cab/FL_${stem}_${ext}_____X86.3643236F_FC70_11D3_A536_0090278A1BB8"
        if [[ -f "$cab_file" ]]; then
            cp -f "$cab_file" "$f"
            replaced=$((replaced + 1))
        fi
    done
    local lib_count
    lib_count="$(find "$TOOLS/msvc8-sp1-libs" -maxdepth 1 -type f | wc -l)"
    echo "Built msvc8-sp1-libs ($lib_count files, $replaced updated from SP1 CAB)"
    [[ "$lib_count" -eq 57 ]] || { echo "Expected 57 files in msvc8-sp1-libs, got $lib_count" >&2; exit 1; }

    echo "Downloading DirectX SDK (April 2007)..."
    download "$DXSDK_URL" "$tmp/dxsdk_apr2007.exe"
    verify_sha256 "$tmp/dxsdk_apr2007.exe" "$DXSDK_SHA256"

    mkdir -p "$tmp/dx" "$tmp/dx_inner"
    7z e -y -o"$tmp/dx" "$tmp/dxsdk_apr2007.exe" dxsdk.exe >/dev/null
    7z x -y -o"$tmp/dx_inner" "$tmp/dx/dxsdk.exe" Include/ Lib/x86/ >/dev/null

    rm -rf "$TOOLS/dxsdk-apr2007"
    mkdir -p "$TOOLS/dxsdk-apr2007/include" "$TOOLS/dxsdk-apr2007/lib"
    cp -a "$tmp/dx_inner/Include/"* "$TOOLS/dxsdk-apr2007/include/"
    for lib in d3d9.lib d3dx9.lib dinput8.lib dsound.lib dxguid.lib; do
        cp -a "$tmp/dx_inner/Lib/x86/$lib" "$TOOLS/dxsdk-apr2007/lib/$lib"
    done
    local inc_count
    inc_count="$(find "$TOOLS/dxsdk-apr2007/include" -maxdepth 1 -type f | wc -l)"
    echo "Extracted dxsdk-apr2007 ($inc_count include files, 5 libs)"
    [[ "$inc_count" -eq 85 ]] || { echo "Expected 85 include files in dxsdk-apr2007, got $inc_count" >&2; exit 1; }
}

# Old SDK caches may contain only headers and import libraries. Extract the
# signed x86 redistributable privately, without changing the Wine system DLLs.
provision_effect_compiler() (
    local sdk="$TOOLS/dxsdk-apr2007" tmp
    if [[ ! -f "$sdk/d3dx9_33.dll" ]]; then
        tmp="$(mktemp -d)"
        trap 'rm -rf "$tmp"' EXIT
        download "$D3DX_CAB_URL" "$tmp/d3dx.cab"
        verify_sha256 "$tmp/d3dx.cab" "$D3DX_CAB_SHA256"
        7z e -y -o"$tmp" "$tmp/d3dx.cab" d3dx9_33.dll >/dev/null
        verify_sha256 "$tmp/d3dx9_33.dll" "$D3DX_DLL_SHA256"
        cp "$tmp/d3dx9_33.dll" "$sdk/d3dx9_33.dll"
    fi
    verify_sha256 "$sdk/d3dx9_33.dll" "$D3DX_DLL_SHA256"
)

provision_codec_compiler() (
    local compiler="$TOOLS/msvc6-8168" tmp root
    if [[ ! -f "$compiler/bin/CL.EXE" || ! -d "$compiler/include" ]]; then
        tmp="$(mktemp -d)"
        trap 'rm -rf "$tmp"' EXIT
        download "$VC6_URL" "$tmp/vc6.tar.gz"
        verify_sha256 "$tmp/vc6.tar.gz" "$VC6_SHA256"
        root="MSVC600-8168-$VC6_COMMIT/VC98"
        tar -xzf "$tmp/vc6.tar.gz" -C "$tmp" "$root/Include" \
            "$root/Bin/"{CL.EXE,C1.DLL,C2.DLL,MSPDB60.DLL}
        mkdir -p "$compiler/bin" "$compiler/include"
        cp -a "$tmp/$root/Bin/." "$compiler/bin/"
        cp -a "$tmp/$root/Include/." "$compiler/include/"
    fi
    PYTHONPATH="$REPO_ROOT/tools" TH123_DEV="$DEV" "$PYTHON" -c 'import codec_build; codec_build.verify()'
)

write_wrappers() {
    mkdir -p "$DEV"
    cat > "$DEV/run-wine-qemu.sh" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
DEV="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export WINEPREFIX="${WINEPREFIX:-$DEV/wineprefix}"
export WINEARCH="${WINEARCH:-win32}"
export WINEDEBUG="${WINEDEBUG:--all}"
export WINEDLLOVERRIDES="${WINEDLLOVERRIDES:-mscoree,mshtml=}"
if ! pgrep -u "$(id -u)" -f "wineserver" >/dev/null 2>&1; then
    _ws="$(command -v wineserver || true)"
    if [[ -z "$_ws" ]]; then
        for _c in /usr/lib/wine/wineserver /usr/lib/wine/wineserver64 /usr/lib/wine/wineserver32; do
            [[ -x "$_c" ]] && _ws="$_c" && break
        done
    fi
    [[ -n "$_ws" ]] && "$_ws" -p >/dev/null 2>&1 || true
fi
exec "$@"
EOF

    cat > "$DEV/msvc-in-container.sh" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
DEV="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
version="${1:?usage: msvc-in-container.sh <sp1|rtm> args...}"
shift
T="$DEV/tools"
win() { printf 'Z:%s' "${1//\//\\}"; }

case "$version" in
    sp1)
        BIN="$T/msvc8-sp1/bin"
        CRT_INC="$T/msvc8-sp1/include"
        CRT_LIB="$T/msvc8-sp1-libs"
        ;;
    rtm)
        BIN="$T/msvc8-rtm/bin"
        CRT_INC="$T/msvc8-rtm/include"
        CRT_LIB="$T/msvc8-rtm/lib"
        ;;
    *)
        echo "msvc-in-container.sh: unknown compiler '$version'" >&2
        exit 2
        ;;
esac
[[ -f "$BIN/cl.exe" ]] || { echo "missing $BIN/cl.exe" >&2; exit 2; }

export INCLUDE="$(win "$CRT_INC");$(win "$T/msvc8-rtm/PlatformSDK/Include");$(win "$T/dxsdk-apr2007/include")"
export LIB="$(win "$CRT_LIB");$(win "$T/msvc8-rtm/PlatformSDK/Lib");$(win "$T/dxsdk-apr2007/lib")"
export WINEPATH="$(win "$BIN")"
unset CL _CL_ LINK _LINK_ || true

export WINEPREFIX="${WINEPREFIX:-$DEV/wineprefix}"
export WINEARCH="${WINEARCH:-win32}"
export WINEDEBUG="${WINEDEBUG:--all}"
# VC8 decodes CP932 sources with the process ANSI code page. Without ACP 932,
# 0x5C trail bytes (such as 8D 5C) are misread as backslash escapes.
export LANG=ja_JP.UTF-8 LC_ALL=ja_JP.UTF-8
exec wine "$BIN/cl.exe" "$@"
EOF

    cat > "$DEV/wine-qemu-loader.sh" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
DEV="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export WINEPREFIX="${WINEPREFIX:-$DEV/wineprefix}"
export WINEARCH="${WINEARCH:-win32}"
export WINEDEBUG="${WINEDEBUG:--all}"
exe="${1:?usage: wine-qemu-loader.sh program.exe [args...]}"
shift
exec wine "$exe" "$@"
EOF

    cat > "$DEV/activate.sh" <<'EOF'
_TH123_DEV="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export TH123_DEV="$_TH123_DEV"
export TH123_ORIGINAL="${TH123_ORIGINAL:-$(dirname "$_TH123_DEV")/th123-original}"
export WINEPREFIX="$_TH123_DEV/wineprefix"
export WINEARCH=win32
export WINEDEBUG=-all
export WINEDLLOVERRIDES="mscoree,mshtml="
if [ -f "$_TH123_DEV/../th123-env/bin/activate" ]; then
    # shellcheck disable=SC1091
    . "$_TH123_DEV/../th123-env/bin/activate"
fi
unset _TH123_DEV
EOF

    chmod +x "$DEV/run-wine-qemu.sh" "$DEV/msvc-in-container.sh" "$DEV/wine-qemu-loader.sh" "$DEV/activate.sh"
}

if [[ -f "$TOOLS/msvc8-sp1/bin/cl.exe" && -f "$TOOLS/msvc8-rtm/bin/cl.exe" \
      && -f "$TOOLS/msvc8-sp1-libs/libcmt.lib" && -f "$TOOLS/dxsdk-apr2007/lib/d3dx9.lib" \
      && -f "$TOOLS/dxsdk-apr2007/lib/dinput8.lib" && -f "$TOOLS/dxsdk-apr2007/lib/dxguid.lib" ]]; then
    echo "Toolchain already present under $TOOLS; skipping downloads."
else
    provision_tools
fi

TH123_DEV="$DEV" "$PYTHON" "$REPO_ROOT/tools/setup_runtime.py"
provision_effect_compiler
provision_codec_compiler
write_wrappers

if [[ ! -f "$DEV/wineprefix/system.reg" ]]; then
    echo "Initializing win32 Wine prefix at $DEV/wineprefix..."
    mkdir -p "$DEV/wineprefix"
    WINEPREFIX="$DEV/wineprefix" WINEARCH=win32 WINEDEBUG=-all \
        WINEDLLOVERRIDES="mscoree,mshtml=" wineboot --init
    WINESERVER="$(find_wineserver)"
    if [[ -n "$WINESERVER" ]]; then
        WINEPREFIX="$DEV/wineprefix" "$WINESERVER" -w
    fi
fi

TH123_DEV="$DEV" "$PYTHON" - <<EOF
import sys
sys.path.insert(0, "$REPO_ROOT/tools")
from project import verify_compiler
verify_compiler("sp1")
verify_compiler("rtm")
print("OK pinned VC6, VC2005 SP1 and RTM compiler/linker fingerprints verified")
EOF
