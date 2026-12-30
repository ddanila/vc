"""The internal editor. What it saves is compared byte for byte."""

NAME = 'A long name.txt'
TEXT = b'first line\r\nsecond line\r\nthird line\r\n'
PAUSE = ('wait', '500')
OPEN = [('type', '{DOWN}{F4}'), ('expect', 'Edit: '), ('expect', 'Free')]


def edit(case, *steps, **options):
    """Open the first file, press the keys, and come back to the panels."""
    keys = [('type', step) if isinstance(step, str) else step for step in steps]
    return case.run(*OPEN, *keys, PAUSE, ('expect', '10Quit'), **options)


SAVE = '{F2}', PAUSE, '{ESC}'


def test(files=None, name=None):
    """Make a test of a function; it starts with these files."""
    def add(function):
        TESTS.append((function, files or {NAME: TEXT}, []))
        return function
    return add


TESTS = []


@test()
def shows(case):
    out = edit(case, ('expect', 'Edit: A long name.txt'), ('expect', 'second line'), ('expect', '4Hex'), ('screen', 'editor'), '{ESC}')
    assert '| first line' in out and '| third line' in out
    assert case.read(NAME) == TEXT


@test()
def insert_and_save(case):
    edit(case, 'New {DOWN}{HOME}X{END}Y', *SAVE)
    assert case.read(NAME) == b'New first line\r\nXsecond lineY\r\nthird line\r\n', case.read(NAME)
    assert case.names() == [NAME]


@test()
def leave_without_saving(case):
    edit(case, 'changed', '{ESC}', ('expect', "You've made changes"), '{RIGHT}{ENTER}')
    assert case.read(NAME) == TEXT


@test()
def save_when_leaving(case):
    edit(case, 'changed ', '{ESC}', ('expect', "You've made changes"), '{ENTER}')
    assert case.read(NAME) == b'changed ' + TEXT


@test()
def go_on_editing(case):
    edit(case, 'a', '{ESC}', ('expect', "You've made changes"), '{ESC}', PAUSE, 'b', *SAVE)
    assert case.read(NAME) == b'ab' + TEXT


@test()
def lines(case):
    """Split a line, join two, and delete one."""
    edit(case, '{RIGHT}{RIGHT}{RIGHT}{RIGHT}{RIGHT}{ENTER}{DOWN}{DOWN}{HOME}{BACKSPACE}{UP}{CTRL-Y}', *SAVE)
    assert case.read(NAME) == b'first\r\nsecond linethird line\r\n', case.read(NAME)


@test()
def delete_and_undo(case):
    edit(case, '{CTRL-Y}{DOWN}{CTRL-U}{CTRL-T}{DEL}', *SAVE)
    assert case.read(NAME) == b'second line\r\nfirst line\r\nline\r\n', case.read(NAME)


@test()
def end_of_file(case):
    edit(case, '{CTRL-PGDN}last{CTRL-PGUP}top ', *SAVE)
    assert case.read(NAME) == b'top ' + TEXT + b'last', case.read(NAME)


@test()
def save_as(case):
    edit(case, 'x', '{SHIFT-F2}', ('expect', 'Save this file as'), 'Another long name.txt{ENTER}', PAUSE,
         ('expect', 'Edit: Another long name.txt'), '{ESC}')
    assert case.read('Another long name.txt') == b'x' + TEXT
    assert case.read(NAME) == TEXT


@test()
def new_file(case):
    case.run(('type', '{SHIFT-F4}'), ('expect', 'Edit the file'), ('type', 'Quite a new file.txt{ENTER}'), ('expect', 'New-file'),
             ('type', '{ENTER}'), ('expect', 'Free'), ('type', 'one{ENTER}two'), ('type', '{F2}'), PAUSE, ('type', '{ESC}'), PAUSE,
             ('expect', '10Quit'))
    assert case.read('Quite a new file.txt') == b'one\r\ntwo'


@test()
def new_file_on_c(case):
    """DOSLFN, which does the long names of C:, answers "path not found" for a file that does not exist."""
    case.run(('type', '{SHIFT-F4}'), ('expect', 'Edit the file'), ('type', 'Quite a new file.txt{ENTER}'), ('expect', 'New-file'),
             ('type', '{ENTER}'), ('expect', 'Free'), ('type', 'one{ENTER}two'), ('type', '{F2}'), PAUSE, ('type', '{ESC}'), PAUSE,
             ('expect', '10Quit'), ('type', 'copy *.* h:\\work\\back.txt{ENTER}'), ('wait', '1500'),
             before='md c:\\w{ENTER}', directory='c:\\w')
    files = {name.upper(): name for name in case.names()}
    assert case.read(files['BACK.TXT']).rstrip(b'\x1a') == b'one\r\ntwo'


@test()
def search(case):
    edit(case, '{F7}', ('expect', 'Search for the string'), 'third{ENTER}', PAUSE, '!', *SAVE)
    assert case.read(NAME) == TEXT.replace(b'third', b'third!'), case.read(NAME)


@test()
def search_fails(case):
    edit(case, '{F7}', ('expect', 'Search for the string'), 'nothing{ENTER}', ('expect', 'Could not find the string'), '{ENTER}', PAUSE,
         '{ESC}')
    assert case.read(NAME) == TEXT


@test({NAME: b'ABCDEFGHIJKLMNOPQRSTUVWXYZ'})
def hexadecimal(case):
    edit(case, '{F4}', ('expect', '41 42 43 44'), '30', '{TAB}z', *SAVE)
    data = case.read(NAME)
    assert data[:1] == b'0' and data[1:2] == b'z' and data[2:] == b'CDEFGHIJKLMNOPQRSTUVWXYZ', data


@test({NAME: b''})
def empty_file(case):
    edit(case, 'text', *SAVE)
    assert case.read(NAME) == b'text'


@test({NAME: b'unix\nlines\n'})
def unix_lines(case):
    edit(case, 'x', *SAVE)
    assert case.read(NAME) == b'xunix\nlines\n'


LONG = b''.join(b'%05d ' % i for i in range(2000)) + b'\r\nnext\r\n'


@test({NAME: LONG})
def long_line(case):
    """A line of 12000 characters, three times the buffer."""
    edit(case, 'x{END}y{DOWN}{HOME}z', *SAVE)
    data = case.read(NAME)
    at = data.index(b'y')    # End stops at the end of the buffer
    assert data[:at] + data[at + 1:] == b'x' + LONG.replace(b'next', b'znext') and 3800 < at < 4000, at


BIG = b''.join(b'This is line %06d of a big file\r\n' % i for i in range(6000))


@test({NAME: BIG})
def big_file(case):
    """More than 64K: insert at both ends."""
    edit(case, 'top ', '{CTRL-PGDN}', PAUSE, 'end', '{UP}{UP}{HOME}up ', *SAVE)
    want = b'top ' + BIG[:-len(b'This is line 000000 of a big file\r\n') * 2]
    want += b'up ' + BIG[len(want) - 4:] + b'end'
    assert case.read(NAME) == want, (len(case.read(NAME)), len(want))


@test({NAME: b'0123456789abcde\n' * 50000})
def too_large(case):
    """800K do not fit: the viewer is offered."""
    case.run(('type', '{DOWN}{F4}'), ('expect', 'is too large for Edit.'), ('type', '{ENTER}'), ('expect', 'View: A long name.txt'),
             ('type', '{ESC}'), PAUSE, ('expect', '10Quit'))
    assert len(case.read(NAME)) == 800000


@test()
def read_only(case):
    (case.work / NAME).chmod(0o444)
    edit(case, 'x', '{F2}', ('expect', 'marked read-only'), '{ENTER}', PAUSE, '{ESC}')
    assert case.read(NAME) == b'x' + TEXT


@test()
def command_afterwards(case):
    """The state of the panels survives editing and then a command."""
    edit(case, 'x', *SAVE, 'echo y > made.txt{ENTER}', ('wait', '1500'), ('expect', 'made.txt'))
    assert case.read(NAME) == b'x' + TEXT


@test({NAME: b'0123456789abcdef' * 24000})
def disk_full(case):
    """384K do not fit on a floppy disk: the text must stay, and nothing of the file."""
    case.make_floppy()
    edit(case, 'x{SHIFT-F2}', ('expect', 'Save this file as'), 'a:\\long file.txt{ENTER}', ('expect', 'There was an error writing the file'),
         '{ENTER}', PAUSE, '{SHIFT-F2}h:\\work\\rescued copy.txt{ENTER}', ('wait', '1500'), '{ESC}')
    assert case.read('rescued copy.txt') == b'x' + case.read(NAME)
    assert case.floppy_files() == []


def session(case, switches, mode):
    """Edit, run a command, and edit again, with the state saved in this way."""
    out = case.run(*OPEN, ('type', 'x{F2}'), PAUSE, ('type', '{ESC}'), PAUSE, ('screen', 'mode'), ('type', 'echo y > made.txt{ENTER}'),
                   ('wait', '1500'), ('expect', 'made.txt'), ('type', '{HOME}{DOWN}{DOWN}{F4}'), ('expect', 'Edit: made.txt'),
                   ('type', 'z{F2}'), PAUSE, ('type', '{ESC}'), PAUSE, ('expect', '10Quit'), switches=switches)
    assert (mode in out) if mode else ('Using' not in out)
    assert case.read(NAME) == b'x' + TEXT
    assert case.read('made.txt') == b'zy \r\n'


@test()
def state_in_xms(case):
    session(case, '', 'Using XMS')


@test()
def state_in_swap_file(case):
    session(case, ' /noxms /noems', 'Using swap file')


@test()
def state_in_memory(case):
    session(case, ' /noxms /noems /noswap', '')


@test({'SHORT.TXT': TEXT})
def without_long_names(case):
    """On a disk of DOS with its driver for long names switched off."""
    case.run(('expect', 'HAS IT'), *OPEN, ('type', 'x{F2}'), PAUSE, ('type', '{ESC}'), PAUSE, ('type', 'copy short.txt h:\\work\\back.txt{ENTER}'),
             ('wait', '1500'), before='doslfn /u{ENTER}md c:\\w{ENTER}copy h:\\work\\short.txt c:\\w{ENTER}c:{ENTER}cls{ENTER}echo HAS{SPACE}IT{ENTER}',
             directory='c:\\w')
    files = {name.upper(): name for name in case.names()}
    assert case.read(files['BACK.TXT']) == b'x' + TEXT
