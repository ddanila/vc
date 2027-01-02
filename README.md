# Volkov Commander — build branch

The `build` branch adds a reproducible build pipeline on top of the master
snapshot. It is intended for experimentation, not as a canonical history of
the sources.

The 4.05 and 4.99 lines live in separate source directories. Point releases
of 4.99 share one history under `versions/4.99/`. For the last 4.99.09 build
with its original scripts, use `git worktree add --detach ../vc-49909 v4.99.09-build`.
Initialize the submodules in that worktree before building.

What's added beyond master:

- `third_party/tasm` — submodule pointing at [zajo/TASM](https://github.com/zajo/TASM),
  providing TASM 4.1, TLINK 7.1, and Borland Make 4.0.
- `third_party/jwasm` — vendored [JWasm](https://github.com/Baron-von-Riedesel/JWasm)
  binaries (Linux x86_64, macOS arm64) for an additive native build of the
  4.99.10 `VC.COM` — no DOS/QEMU needed. TASM remains the canonical
  toolchain; see `third_party/jwasm/README.md` for provenance and the
  known encoding differences.
- `versions/4.99/` — minimal compile fixes (DGROUP overflow,
  duplicated `DS:` prefix, encoding-safe rewrite of CP866 string data).
- `build.sh` — wrapper that boots MS-DOS 4.0 in QEMU
  (`floppy-minimal.img` from [ddanila/msdos release 0.3](https://github.com/ddanila/msdos/releases/tag/0.3))
  with TASM and the per-version source tree on a FAT16 data disk, and runs
  each version's `MAKE.BAT` to produce native artifacts.
- `.github/workflows/build.yml` — CI matrix that runs the same build for
  4.05 and 4.99.10 inside `ghcr.io/ddanila/msdos/ci` with KVM, uploading
  `*.COM`/`*.EXE`/`*.OVL` as workflow artifacts.
- `third_party/kvikdos`, `tests/`, top-level `Makefile`,
  `.github/workflows/e2e.yml` — end-to-end test pipeline. Two layers per
  version: a kvikdos suite that drives the built binaries through a soft
  8086 + DOS-syscall emulator (submodule pointing at the maintained
  [ddanila/kvikdos](https://github.com/ddanila/kvikdos) fork), and a QEMU
  smoke test that boots real DOS with the same artifacts. For 4.99.10
  there are also tests with long file names in QEMU.

Local quick start:

```sh
git clone --recurse-submodules -b build https://github.com/ddanila/vc
cd vc
./build.sh           # builds both versions
./build.sh 4.99.10   # builds one
```

Output lands in `build/<version>/`. The script uses local tools when available and otherwise runs the CI image in Docker.

`make vc-4.99.10` writes to the same directory as `./build.sh 4.99.10` and
skips files that are already up to date. To build and check with JWasm beside
the TASM artifacts, use `make vc-4.99.10 OUT=build/4.99.10/native`.

Testing the built artifacts:

```sh
make test                  # everything, both versions
make test-kvikdos-4.05     # kvikdos suite per version
make test-kvikdos-4.99.10
make test-qemu-4.05        # QEMU smoke per version
make test-qemu-4.99.10
make test-lfn-4.99.10      # long file names, on ddanila/msdos with LFN.EXE
```

See `TESTING.md` for the current pass/fail state and the version-specific
quirks the harness branches on.

## Volkov Commander 4.99.10

This port follows [Serge Vakulenko’s work](https://github.com/sergev/Volkov-Commander)
in [issue #44](https://github.com/ddanila/vc/issues/44). Its source lives in
`versions/4.99/`. Run `make vc-4.99.10` to assemble the program and overlay
in `build/4.99.10/` with the bundled JWasm and check the 64 KiB segment limits.

- `make test-kvikdos-4.99.10` runs the emulator tests including the editor.
  Initialize the kvikdos submodule first. The build patches a temporary copy
  of the emulator to clear carry after a successful DOS Get Current Directory call.
- `make package-4.99.10` creates `build/vc49910.zip` including the help file,
  settings, menus, documentation and license.
- `make test-lfn-4.99.10` tests the program and the package with long file
  names, on ddanila/msdos with its `LFN.EXE`. See `TESTING.md`.

### Testing with ddanila/msdos

Run `make test-4.99.10` for the kvikdos suite and the QEMU test. The latter
prefers a copy of `../msdos/out/floppy.img` from the
[MS-DOS 6.22-compatible build](https://github.com/ddanila/msdos) after
`make deploy`. Without that image it uses the same minimal DOS floppy as
`build.sh`. Use `make test-qemu-4.99.10 QEMU_DOS_IMAGE=/path/to/floppy.img`
to run QEMU alone with another copy of that image. Install QEMU, mtools,
Python 3 and GNU coreutils on the host.

QEMU boots the packaged release without a C: drive, checks the version and
F1 help, creates an 8.3 file with Shift-F4, finds it with Alt-F7 and checks
the saved bytes. This test uses short names; `test-lfn-4.99.10` covers
long ones.
