#!/usr/bin/env bash
# Build the VC source trees under versions/.
#
# 4.99.10 is assembled on the host with the bundled JWasm, see tools/4.99.mk.
# 4.05 still needs TASM 4.1 / TLINK 7.1 from the third_party/tasm submodule,
# executed under MS-DOS 4.0 in QEMU:
#
#   boot floppy : floppy-minimal.img from ddanila/msdos release 0.3
#                  + AUTOEXEC.BAT, EXIT.COM, MARK.COM
#   data disk   : 32 MB FAT16 image as IDE drive C:, holds TASM, source and
#                  receives the build artifacts
#
# The 32 MB / FAT16 / FAT-cluster=8 / hidden-sectors=63 layout below was
# reverse-engineered from a known-good image produced for ddanila/aml2. The
# critical detail is the OEM ID at offset 0x03 of the partition's boot
# sector: it MUST be a recognised "MSDOS<n>.0" string ("MSDOS4.0" matching
# our booting DOS or "MSDOS5.0" both work) or DOS 4.0 mounts the partition
# but reads from misaligned sectors — writes appear to succeed but show up
# at wrong clusters from mtools' perspective. mformat's default
# "MTOO<version>" OEM ID trips this; we overwrite it with dd after mformat.
#
# Two ways to run the build:
#   - docker mode: wrap ourselves in the CI container image. Closest to CI.
#   - native mode: run the build steps directly on the host. 4.99.10 needs
#     make, python3 and JWasm; 4.05 needs nasm / qemu-system-i386 / mtools /
#     coreutils. Useful when the CI image isn't reachable (e.g.
#     corp-policy-blocked ghcr.io on macOS).
# Selection:
#   VC_BUILD_MODE=docker  - always wrap in docker
#   VC_BUILD_MODE=native  - always run on the host (errors if a tool is missing)
#   VC_BUILD_MODE=auto    - native if all tools are present, else docker
#                           (default)
# Inside the docker wrap and inside the CI container we re-enter this script
# with VC_BUILD_IN_CONTAINER=1, which means "skip mode selection, run build".
#
# Usage:
#   ./build.sh                          # build all known versions
#   ./build.sh 4.05                     # build a single version
#   VC_BUILD_MODE=native ./build.sh     # force native, fail if tools missing
#   VC_BUILD_MODE=docker ./build.sh     # force docker
#
# Output: build/<version>/ contains the produced .COM/.EXE/.OVL artifacts.

set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
IMAGE="${VC_BUILD_IMAGE:-ghcr.io/ddanila/msdos/ci:latest}"
TASM_BIN="$ROOT/third_party/tasm/BIN"
CACHE="$ROOT/build/.cache"
FLOPPY_URL="https://github.com/ddanila/msdos/releases/download/0.3/floppy-minimal.img"

versions=("$@")
if [[ ${#versions[@]} -eq 0 ]]; then
    versions=(4.05 4.99.10)
fi
need_tasm=0
need_jwasm=0
for v in "${versions[@]}"; do
    case "$v" in
        4.05)    need_tasm=1 ;;
        4.99.10) need_jwasm=1 ;;
        *) echo "unknown version '$v' (known: 4.05, 4.99.10)" >&2; exit 1 ;;
    esac
done

if [[ "$need_tasm" == 1 && ! -d "$TASM_BIN" ]]; then
    echo "third_party/tasm not initialised. Run: git submodule update --init third_party/tasm" >&2
    exit 1
fi
mkdir -p "$CACHE"

download() {
    local url="$1" out="$2"
    if command -v curl >/dev/null 2>&1; then
        curl -fL --retry 3 -o "$out.tmp" "$url"
    elif command -v wget >/dev/null 2>&1; then
        wget -q -O "$out.tmp" "$url"
    else
        python3 -c "import sys,urllib.request as u; u.urlretrieve(*sys.argv[1:])" "$url" "$out.tmp"
    fi
    mv "$out.tmp" "$out"
}

if [[ "$need_tasm" == 1 && ! -f "$CACHE/floppy-minimal-0.3.img" ]]; then
    echo "==> caching $FLOPPY_URL"
    download "$FLOPPY_URL" "$CACHE/floppy-minimal-0.3.img"
fi

# Is there a JWasm for this host: $JWASM or a bundled one?
have_jwasm() {
    [[ -n "${JWASM:-}" ]] && return 0
    case "$(uname -s)-$(uname -m)" in
        Linux-x86_64|Darwin-arm64) return 0 ;;
        *) return 1 ;;
    esac
}

# Tools the build steps need on the host (or inside the container).
NATIVE_TOOLS=()
if [[ "$need_tasm" == 1 ]]; then
    NATIVE_TOOLS+=(nasm qemu-system-i386 mcopy mformat mpartition mmd truncate timeout dd)
fi
if [[ "$need_jwasm" == 1 ]]; then
    NATIVE_TOOLS+=(make python3)
fi
have_native_tools() {
    if [[ "$need_jwasm" == 1 ]] && ! have_jwasm; then return 1; fi
    local t
    for t in "${NATIVE_TOOLS[@]}"; do
        command -v "$t" >/dev/null 2>&1 || return 1
    done
}

# Outer pass: pick docker or native unless the caller already opted in to
# running build steps directly (VC_BUILD_IN_CONTAINER=1, set by the docker
# wrap itself and by the GitHub Actions workflow).
if [[ "${VC_BUILD_IN_CONTAINER:-0}" != "1" ]]; then
    mode="${VC_BUILD_MODE:-auto}"
    case "$mode" in
        docker)
            wrap=1 ;;
        native)
            have_native_tools || {
                echo "VC_BUILD_MODE=native but missing one of: ${NATIVE_TOOLS[*]}" >&2
                if [[ "$need_jwasm" == 1 ]] && ! have_jwasm; then
                    echo "no bundled JWasm for this host; set JWASM=/path/to/jwasm" >&2
                fi
                exit 1
            }
            wrap=0 ;;
        auto)
            if have_native_tools; then wrap=0; else wrap=1; fi ;;
        *)
            echo "VC_BUILD_MODE must be one of: docker, native, auto (got: $mode)" >&2
            exit 1 ;;
    esac
    if [[ "$wrap" == 1 ]]; then
        kvm_opts=()
        [[ -e /dev/kvm ]] && kvm_opts=(--device /dev/kvm)
        exec docker run --rm \
            -v "$ROOT":/repo:rw \
            -w /repo \
            -e VC_BUILD_IN_CONTAINER=1 \
            ${kvm_opts[@]+"${kvm_opts[@]}"} \
            "$IMAGE" \
            ./build.sh "$@"
    fi
fi

# === From here we run the build steps directly: either inside
# === ghcr.io/ddanila/msdos/ci, or natively on a host with NATIVE_TOOLS.

# MARK.COM writes the first character of its tail (DOS PSP[80h]) to QEMU's
# debugcon (port 0xE9) and to COM1 after a 115200 8N1 UART init, giving us
# two independent traces of how far AUTOEXEC.BAT got. EXIT.COM emits 'D' the
# same way and then triggers isa-debug-exit (port 0xF4) for clean shutdown.
cat > "$CACHE/mark.asm" <<'ASM'
        org     100h
        mov     si, 81h
        lodsb
        cmp     al, 20h
        jne     .have
        lodsb
.have:  mov     bl, al
        call    write_byte
        mov     ax, 4C00h
        int     21h

write_byte:
        mov     al, bl
        mov     dx, 0E9h
        out     dx, al
        mov     dx, 3FBh
        mov     al, 80h
        out     dx, al
        mov     dx, 3F8h
        mov     al, 1
        out     dx, al
        mov     dx, 3F9h
        xor     al, al
        out     dx, al
        mov     dx, 3FBh
        mov     al, 03h
        out     dx, al
        mov     dx, 3F8h
        mov     al, bl
        out     dx, al
        ret
ASM
cat > "$CACHE/exit.asm" <<'ASM'
        org     100h
        mov     bl, 'D'
        mov     dx, 0E9h
        mov     al, bl
        out     dx, al
        mov     dx, 3FBh
        mov     al, 80h
        out     dx, al
        mov     dx, 3F8h
        mov     al, 1
        out     dx, al
        mov     dx, 3F9h
        xor     al, al
        out     dx, al
        mov     dx, 3FBh
        mov     al, 03h
        out     dx, al
        mov     dx, 3F8h
        mov     al, bl
        out     dx, al
        ; flush DOS disk buffers before yanking the cord
        mov     ah, 0Dh
        int     21h
        mov     dx, 0F4h
        xor     al, al
        out     dx, al
        mov     ax, 4C00h
        int     21h
ASM

# Build recipe of 4.05: list of DOS commands run from C:\SRC after
# PATH=C:\TASM. Inlined into BUILD.BAT with line-by-line redirection of
# stdout into C:\BUILD.LOG.
recipe_4_05='TASMX /z/m9/kh10000 VC;
TLINK /t/x VC;
TASMX /z/m9/kh10000 VCSETUP;
TLINK /t/x VCSETUP;
DEL *.OBJ'

# TASM essentials needed by TASMX 4.1: TASMX itself, TLINK, TLINK config,
# the 16-bit DPMI overlay, and Borland's Run-Time Manager. Without RTM.EXE
# and DPMI16BI.OVL TASMX prints "Stub error (200x)" on its own.
TASM_FILES=(TASMX.EXE TLINK.EXE TLINK.CFG DPMI16BI.OVL RTM.EXE)

build_4_05() {
    local version=4.05
    local src="$ROOT/versions/$version"
    local out="$ROOT/build/$version"
    local stage="$out/stage"

    echo "==> building $version"
    rm -rf "$out"
    mkdir -p "$stage"

    cp "$CACHE/floppy-minimal-0.3.img" "$stage/boot.img"

    # 32 MB raw HDD, single FAT16 partition starting at sector 63. Geometry
    # 64 cyls / 16 heads / 63 secs == 64512 sectors == 32 MB exact.
    truncate -s 33030144 "$stage/work.img"

    cat > "$stage/AUTOEXEC.BAT" <<'DOS'
@ECHO OFF
A:\MARK.COM A
C:
PATH=C:\TASM
CD \SRC
A:\MARK.COM S
CALL C:\BUILD.BAT
A:\MARK.COM B
A:\EXIT.COM
DOS

    {
        echo '@ECHO OFF'
        printf 'A:\\MARK.COM 1\n'
        printf 'ECHO ----- build %s start ----- > C:\\BUILD.LOG\n' "$version"
        printf 'A:\\MARK.COM 2\n'
        local step=3
        while IFS= read -r cmd; do
            [[ -z "$cmd" ]] && continue
            printf '%s >> C:\\BUILD.LOG\n' "$cmd"
            printf 'A:\\MARK.COM %d\n' "$step"
            step=$((step + 1))
        done <<< "$recipe_4_05"
        printf 'DIR /B >> C:\\BUILD.LOG\n'
        printf 'A:\\MARK.COM 9\n'
    } > "$stage/BUILD.BAT"

    export MTOOLS_SKIP_CHECK=1
    cd "$stage"

    nasm -f bin -o EXIT.COM "$CACHE/exit.asm"
    nasm -f bin -o MARK.COM "$CACHE/mark.asm"

    cat > "$stage/mtoolsrc" <<EOF
drive a: file="$stage/boot.img"
drive c: file="$stage/work.img" partition=1
EOF
    export MTOOLSRC="$stage/mtoolsrc"

    mpartition -I c:
    mpartition -c -t 64 -h 16 -s 63 -b 63 -l 64449 -T 6 c:
    mformat -H 63 -c 8 c:

    # Replace mtools' "MTOO<ver>" OEM ID at offset 0x03 of the partition's
    # boot sector (file offset 32256 + 3) with "MSDOS4.0". DOS 4.0 mis-mounts
    # the FAT otherwise — see the file header comment. Confirmed working with
    # both "MSDOS4.0" and "MSDOS5.0"; we use the former since that matches
    # the booting DOS version.
    printf 'MSDOS4.0' | dd of="$stage/work.img" bs=1 \
        seek=$((32256 + 3)) count=8 conv=notrunc status=none

    mmd c:SRC c:TASM
    mcopy "$src"/* c:SRC/
    for f in "${TASM_FILES[@]}"; do
        mcopy "$TASM_BIN/$f" c:TASM/
    done
    mcopy -t BUILD.BAT c:

    mcopy -o -t AUTOEXEC.BAT a:
    mcopy -o EXIT.COM        a:
    mcopy -o MARK.COM        a:

    timeout 240 qemu-system-i386 \
        -display none \
        -serial "file:$stage/serial.log" \
        -debugcon "file:$stage/debugcon.log" \
        -machine pc,accel=kvm:tcg \
        -m 16 \
        -drive if=floppy,index=0,format=raw,file=boot.img,cache=writethrough \
        -drive if=ide,format=raw,file=work.img,cache=writethrough \
        -boot a \
        -no-reboot \
        -device isa-debug-exit,iobase=0xf4,iosize=0x04 \
        || true

    echo "    debugcon trace: $(tr -d '\0' < "$stage/debugcon.log" 2>/dev/null || true)"

    mcopy c:BUILD.LOG "$stage/build.log" 2>/dev/null || true
    if [[ -f "$stage/build.log" ]]; then
        echo "--- BUILD.LOG ---" >&2
        cat "$stage/build.log" >&2
        echo "--- end BUILD.LOG ---" >&2
    fi

    cd "$ROOT"

    mkdir -p "$stage/artifacts"
    mcopy -s c:SRC "$stage/artifacts/" 2>/dev/null || true

    local copied=0
    shopt -s nullglob nocaseglob
    if [[ -d "$stage/artifacts/SRC" ]]; then
        for f in "$stage/artifacts/SRC"/*.com "$stage/artifacts/SRC"/*.exe "$stage/artifacts/SRC"/*.ovl; do
            [[ -f "$f" ]] || continue
            local base
            base="$(basename "$f")"
            if [[ ! -e "$src/$base" ]]; then
                cp "$f" "$out/"
                copied=$((copied + 1))
            fi
        done
    fi
    shopt -u nullglob nocaseglob

    if [[ "$copied" -eq 0 ]]; then
        echo "no artifacts produced for $version" >&2
        return 1
    fi
    echo "==> $version: $copied artifact(s) in $out"
}

build_4_99_10() {
    echo "==> building 4.99.10"
    rm -rf "$ROOT/build/4.99.10"
    make -C "$ROOT" vc-4.99.10
}

for v in "${versions[@]}"; do
    case "$v" in
        4.05)    build_4_05 ;;
        4.99.10) build_4_99_10 ;;
    esac
done
