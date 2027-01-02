# Testing

The `build` branch ships two test layers per VC version, and a third one
for 4.99.10:

* **kvikdos** — drives `build/<version>/VC.COM` (+ `VC.OVL` on 4.99.10)
  through a soft 8086 + DOS-syscall emulator. Each test group is a
  small C binary that reads/writes the emulated screen and key buffer.
* **QEMU smoke** — boots real DOS in QEMU with the same artifacts on
  a boot floppy and checks a few panel screens.
* **Long names** (4.99.10) — boots
  [ddanila/msdos](https://github.com/ddanila/msdos) with its `LFN.EXE`
  in QEMU and works with long-named files on a FAT16 disk. mtools
  checks the results from outside DOS. FAT32, Windows 9x and DOSLFN are
  not tested.

All run from the same top-level `Makefile`.

## Layout

* `third_party/kvikdos` — submodule (the `improvements` branch tip).
* `tests/test_common.h`, `tests/fixtures/`, `tests/test_*.c` — the
  kvikdos suite. `setup_fixtures()` lays out a temp dir per test;
  when `VC_OVL_PATH` is set it also drops `KVIKPROG.OVL`, `VC.OVL`,
  and the captured 4.99 INI next to the program. `test_is_vc_499()`
  is the version split that test code branches on.
* `tests/test_volkov_e2e.sh`, `tests/screen_expect.py` — the QEMU
  smoke. Takes a `<version>` argument. For 4.99.10 the packaged test prefers
  `../msdos/out/floppy.img` when available. Set `QEMU_DOS_IMAGE` to override it.
* `tests/lfn/` — the tests with long names. Set `DOS_IMAGE` to use another
  floppy, such as `out/floppy-extras.img` from `make extras-floppy` in
  ddanila/msdos. They need QEMU and mtools.
* `tools/dos_floppy.py` — downloads the released DOS floppies for the tests
  and the 4.05 build to `build/.cache/`, and checks them by checksum.
* `.github/workflows/e2e.yml` — CI matrix that builds, runs all
  layers, and uploads artifacts per version.

## Running

```sh
make build-tests
make test-kvikdos-4.05
make test-kvikdos-4.99.10
make test-qemu-4.05
make test-qemu-4.99.10
make test-lfn-4.99.10
make test                   # all of the above
```

## Per-version status

* **VC 4.05** — kvikdos suite ✅, QEMU smoke ✅.
* **VC 4.99.10** runs the base and editor groups with a patched copy of
  kvikdos. Its test executables live under `build/tests/`.

## 4.99.10 quirks the harness branches on

These are the recurring places `test_is_vc_499()` (or its Makefile
equivalent) triggers a different code path. Useful context when
adding new tests:

* **Numpad scancodes leak to cmdline.** Gray-* / Numpad-+ / Numpad--
  reach the command line as literal characters instead of "invert
  selection" / "select by pattern" / "deselect by pattern". Tests
  use Insert toggling for deselect and skip the pattern-based group.
* **Dropdown layout changes.** The Left/Right "view mode" dropdown
  inserts `Description` and `Quick view` above `Tree`, so position-
  based DOWN×N walks land on the wrong item. Tests use letter
  hotkeys (`type_string("t")` for Tree, `"b"` for Brief).
* **F3/F4 open a confirmation dialog.** "View the file: …" /
  "Edit the file: …" appears before the viewer/editor opens. Tests
  Enter-confirm if the dialog is detected.
* **Help viewer hyperlinks are unstable.** F7 search, Tab+Enter on
  links, and ESC-after-link reliably tear VC down under the
  overlay. The deep help-traversal subtests skip under 4.99.
* **Ctrl+I (= Tab) is unbound.** 4.05 binds it to "insert selected
  filenames"; 4.99 treats it as a plain Tab and switches the active
  panel. The corresponding subtest skips under 4.99.
* **Single ESC closes help.** 4.05 needs two; under 4.99 the second
  ESC at the panels exits VC. Tests gate the second ESC.

If 4.99 ever gains a binding that lets one of these subtests run as
written, the gate is a local `if (test_is_vc_499())` and is
straightforward to flip.
