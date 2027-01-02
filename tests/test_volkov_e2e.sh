#!/bin/bash
# QEMU smoke test: boot a built VC.COM under real DOS in qemu-system-i386
# and verify the panel renders. Uses the floppy image that build.sh
# boots for 4.05 (build/.cache/floppy-minimal-0.3.img).
#
# Usage: test_volkov_e2e.sh <version>
#   version: 4.05 | 4.99.10
# QEMU_DOS_IMAGE is another floppy for 4.99.10.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"

VERSION="${1:-${VC_E2E_VERSION:-4.05}}"
VC_BINARY="$REPO_ROOT/build/$VERSION/VC.COM"

programs=(VC.COM)
if [[ "$VERSION" == "4.99.10" ]]; then programs+=(VC.OVL VC.HLP); fi
for program in "${programs[@]}"; do
    if [[ ! -f "$REPO_ROOT/build/$VERSION/$program" ]]; then
        echo "ERROR: build/$VERSION/$program not found — run ./build.sh $VERSION first" >&2
        exit 1
    fi
done

CACHE="$REPO_ROOT/build/.cache"
BASE_IMG="$CACHE/floppy-minimal-0.3.img"
if [[ "$VERSION" == "4.99.10" && -n "${QEMU_DOS_IMAGE:-}" ]]; then
    BASE_IMG="$QEMU_DOS_IMAGE"
    if [[ ! -f "$BASE_IMG" ]]; then
        echo "Missing QEMU_DOS_IMAGE: $BASE_IMG" >&2
        exit 1
    fi
fi
DOS_IMAGE_URL="${DOS_IMAGE_URL:-https://github.com/ddanila/msdos/releases/download/0.3/floppy-minimal.img}"

OUT_DIR="$REPO_ROOT/build/$VERSION/stage/e2e"
mkdir -p "$OUT_DIR"
BOOT_IMG="$OUT_DIR/volkov-e2e.img"
AUTOEXEC="$OUT_DIR/AUTOEXEC.BAT"
QMP_SOCK="$OUT_DIR/volkov-e2e-qmp.sock"
SCREEN_LOG="$OUT_DIR/volkov-e2e-screen.log"

PASS=0
FAIL=0
QEMU_PID=""
PACKAGE_DIR=""

ok()   { echo "  PASS: $1"; PASS=$((PASS + 1)); }
fail() { echo "  FAIL: $1"; FAIL=$((FAIL + 1)); }

cleanup() {
    if [[ -n "$QEMU_PID" ]]; then
        kill "$QEMU_PID" 2>/dev/null || true
        wait "$QEMU_PID" 2>/dev/null || true
    fi
    if [[ -n "${PACKAGE_DIR:-}" ]]; then rm -rf "$PACKAGE_DIR"; fi
    rm -f "$QMP_SOCK" "$AUTOEXEC"
}

trap cleanup EXIT

if [[ ! -f "$BASE_IMG" ]]; then
    echo "Downloading minimal DOS floppy from $DOS_IMAGE_URL ..."
    mkdir -p "$CACHE"
    python3 - "$DOS_IMAGE_URL" "$BASE_IMG" <<'PY'
import shutil, sys, urllib.request
url, dest = sys.argv[1], sys.argv[2]
with urllib.request.urlopen(url) as r, open(dest, "wb") as out:
    shutil.copyfileobj(r, out)
PY
fi

echo "=== Volkov Commander DOS e2e ($VERSION) ==="
echo "VC.COM: $VC_BINARY"

cp "$BASE_IMG" "$BOOT_IMG"
if [[ "$VERSION" == "4.99.10" ]]; then
    # Leave the DOS utilities in the root. VC.INI names a missing C: drive.
    PACKAGE_DIR=$(mktemp -d "$OUT_DIR/package.XXXXXX")
    # Pack the programs of this build: build/vc49910.zip may be older.
    python3 "$REPO_ROOT/tools/package.py" "$REPO_ROOT/build/$VERSION" "$OUT_DIR/package.zip"
    python3 -m zipfile -e "$OUT_DIR/package.zip" "$PACKAGE_DIR"
    mmd -i "$BOOT_IMG" ::VC
    mcopy -o -i "$BOOT_IMG" "$PACKAGE_DIR"/* ::VC/
    printf '@ECHO OFF\r\nCD VC\r\nVC.COM\r\n' > "$AUTOEXEC"
else
    mcopy -o -i "$BOOT_IMG" "$VC_BINARY" ::VC.COM
    printf '@ECHO OFF\r\nVC.COM\r\n' > "$AUTOEXEC"
fi
mcopy -o -i "$BOOT_IMG" "$AUTOEXEC" ::AUTOEXEC.BAT

echo "Booting QEMU ..."
rm -f "$QMP_SOCK" "$SCREEN_LOG"
timeout 90 qemu-system-i386 \
    -display none \
    -monitor none \
    -serial none \
    -drive if=floppy,index=0,format=raw,file="$BOOT_IMG" \
    -boot a \
    -m 4 \
    -qmp unix:"$QMP_SOCK",server,nowait \
    >"$OUT_DIR/qemu.log" 2>&1 &
QEMU_PID=$!

for _ in $(seq 1 50); do
    [[ -S "$QMP_SOCK" ]] && break
    sleep 0.2
done

if [[ ! -S "$QMP_SOCK" ]]; then
    echo "ERROR: QMP socket did not appear"
    exit 1
fi

echo "Waiting for Volkov Commander screen ..."
rules=('Help' '' 'View' '' 'Quit' '')
if [[ "$VERSION" == "4.99.10" ]]; then
    # Both panels cover the banner. Toggle them, open help and return.
    rules=('10Quit' 'ctrl-o' 'Version 4.99.10' 'ctrl-o' '10Quit' 'f1'
           'About the Commander' 'esc' '10Quit' 'shift-f4'
           'Edit the file' 'v+c+t+e+s+t+dot+t+x+t+ret' 'New-file' 'ret'
           'Free' 'o+n+e+ret+t+w+o+f2' 'two' 'esc' '10Quit' 'alt-f7'
           'Containing' 'v+c+t+e+s+t+dot+t+x+t+ret'
           '1 file and 0 directories' 'f10' '10Quit' '')
fi
python3 "$REPO_ROOT/tests/screen_expect.py" "$QMP_SOCK" "$SCREEN_LOG" "${rules[@]}"

kill "$QEMU_PID" 2>/dev/null || true
wait "$QEMU_PID" 2>/dev/null || true
QEMU_PID=""

echo ""
echo "--- Volkov Commander checks ($VERSION) ---"

if [[ -s "$SCREEN_LOG" ]]; then
    ok "Screen log created"
else
    fail "Screen log missing or empty"
fi

if grep -q "Volkov Commander" "$SCREEN_LOG"; then
    ok "Volkov Commander banner rendered"
else
    fail "Volkov Commander banner not found"
fi

if grep -q "Help" "$SCREEN_LOG" && grep -q "Quit" "$SCREEN_LOG"; then
    ok "Function-key bar rendered (Help…Quit)"
else
    fail "Function-key bar incomplete"
fi

if grep -qi "vc[ .]*com" "$SCREEN_LOG"; then
    ok "Directory panel shows injected VC.COM"
else
    fail "Directory panel does not show VC.COM"
fi

if grep -q "=== Final screen ===" "$SCREEN_LOG"; then
    ok "Final screen captured"
else
    fail "Final screen not captured"
fi

if [[ "$VERSION" == "4.99.10" ]]; then
    if mtype -i "$BOOT_IMG" ::VC/VCTEST.TXT | cmp - <(printf 'one\r\ntwo'); then
        ok "Editor saved the exact DOS text"
    else
        fail "Editor output differs"
    fi
fi

if [[ $FAIL -gt 0 ]]; then
    echo ""
    echo "--- screen log ---"
    cat "$SCREEN_LOG" 2>/dev/null || true
    echo "--- end screen log ---"
fi

echo ""
echo "Results: $PASS passed, $FAIL failed"
[[ $FAIL -eq 0 ]]
