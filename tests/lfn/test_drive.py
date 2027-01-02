"""VC starts when it cannot read the drive of a panel in VC.INI."""

# Save the setup with C:\WORK on the left and B: on the right, and quit.
SAVE = [('type', 'b:{ENTER}'), ('expect', 'B:\\>'), ('wait', '700'), ('type', '{CTRL-F1}'), ('wait', '700'), ('type', '{TAB}'),
        ('expect', 'C:\\WORK>'), ('wait', '700'), ('type', '{SHIFT-F9}'), ('expect', 'Save the current setup'), ('type', '{ENTER}'),
        ('expect', '2Menu')]


def no_disk(case):
    """VC asks for the disk in its own window. DOS must not ask before, when
    the answer could only be to stop VC or to forget the drive."""
    case.make_floppy()
    case.run(*SAVE, ('type', '{F10}'), ('wait', '700'), ('type', '{ENTER}'), ('wait', '700'), ('eject', 'floppy1'),
             ('type', 'cls{ENTER}c:\\vc\\vc{ENTER}'), ('expect', "Can't read the disk in drive B:"), ('type', '{ESC}'))


def no_drive(case):
    """The panel shows the root of the current drive."""
    case.make_floppy()
    case.run(*SAVE)
    setup = case.vc / 'VC.INI'
    data = setup.read_bytes()[:-2]    # without the checksum, the sum of the bytes
    assert data.count(b'B:\\') == 1, data
    data = data.replace(b'B:\\', b'E:\\')
    setup.write_bytes(data + (sum(data) & 0xffff).to_bytes(2, 'little'))
    case.run(('expect', ' C:\\WORK '), ('expect', ' C:\\ '))


TESTS = [(test, {}, []) for test in (no_disk, no_drive)]
