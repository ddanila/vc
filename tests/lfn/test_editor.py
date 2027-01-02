"""The internal editor. What it saves is compared byte for byte."""
import re
import zipfile

import machine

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
def new_file(case, **options):
    case.run(('type', '{SHIFT-F4}'), ('expect', 'Edit the file'), ('type', 'Quite a new file.txt{ENTER}'), ('expect', 'New-file'),
             ('type', '{ENTER}'), ('expect', 'Free'), ('type', 'one{ENTER}two'), ('type', '{F2}'), PAUSE, ('type', '{ESC}'), PAUSE,
             ('expect', '10Quit'), **options)
    assert case.read('Quite a new file.txt') == b'one\r\ntwo'


@test()
def new_file_error3(case):
    """DOSLFN answers "path not found" for a file that does not exist."""
    new_file(case, error3=True)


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


@test({NAME: LONG})
def join_to_long_line(case):
    """Only the line end goes, also when the line above is longer than the buffer."""
    edit(case, '{DOWN}{HOME}{BACKSPACE}', *SAVE)
    assert case.read(NAME) == LONG.replace(b'\r\nnext', b'next'), len(case.read(NAME))


@test({NAME: LONG})
def undo_in_long_line(case):
    """^Y and ^K delete no more than ^U brings back."""
    edit(case, '{CTRL-Y}{CTRL-U}{HOME}{RIGHT}{CTRL-K}{CTRL-U}', *SAVE)
    assert case.read(NAME) == LONG, len(case.read(NAME))


LINE = b''.join(b'%05d ' % i for i in range(645))


@test({NAME: LINE + b'\r\nnext\r\n', 'z.zz': b''})
def undo_full_buffer(case):
    """A line that fills the buffer, and its line end, spoil neither the text
    nor VC.EXT, which lies behind the buffers."""
    (case.vc / 'VC.EXT').write_bytes(b'zz: echo y > made.txt\r\n')
    more = 'x' * (4000 - len(LINE))
    edit(case, more + '{CTRL-Y}{CTRL-U}{CTRL-U}', *SAVE, PAUSE, '{END}', PAUSE, '{ENTER}', ('wait', '1500'), ('expect', 'made.txt'))
    line = more.encode() + LINE + b'\r\n'
    assert case.read(NAME) == line * 2 + b'next\r\n', len(case.read(NAME))


@test()
def no_room(case):
    """What does not fit is not inserted; the text keeps its end."""
    out = edit(case, PAUSE, ('screen', 'size'), '{ESC}')
    size = int(re.search(r'([\d,]+) Free', out).group(1).replace(',', '')) + len(TEXT)
    first, rest = b'the first line\r\n', b'0123456789abcd\r\n' * (size // 16 - 5) + b'end'
    (case.work / NAME).write_bytes(first + rest)
    edit(case, PAUSE, '{CTRL-Y}' + '{CTRL-U}' * 7, ('wait', '1000'), 'x' * 20, ('wait', '1000'), ('screen', 'full'), '{ENTER}', *SAVE, ('wait', '1500'))
    data, pasted = case.read(NAME), (size - len(rest) - 1) // len(first)
    assert len(data) == size - 1 and data == first * pasted + b'x' * (size - 1 - len(rest) - pasted * len(first)) + rest, (
        size, len(data), data[:150], data[-20:])


def archive(case, name='README.TXT', text=TEXT):
    """An archive with one file. A copy of the file plays the unpacker."""
    with zipfile.ZipFile(case.work / 'a.zip', 'w') as file:
        file.writestr(name, text)
    (case.vc / 'INSIDE').write_bytes(text)
    (case.vc / 'VCARCH.EXT').write_bytes(b'ZIP: -\r\n  -\r\n  a:\\command.com /c copy c:\\vc\\inside %s\r\n' % name.encode())


ENTER_ARCHIVE = [('type', '{END}'), PAUSE, ('type', '{ENTER}'), ('expect', 'readme.txt'), ('type', '{DOWN}')]


@test()
def save_from_archive(case):
    """F2 asks for a name, the temporary file does not stay, and the history of names is in order."""
    archive(case)
    case.run(*ENTER_ARCHIVE, ('type', '{F4}'), ('expect', 'Edit: readme.txt'), ('type', 'x{F2}'), ('expect', 'Save this file as'),
             ('type', 'c:\\work\\new.txt{ENTER}'), ('expect', 'Edit: c:\\work\\new.txt'), PAUSE, ('type', '{ESC}'), ('expect', '10Quit'),
             PAUSE, ('type', '{SHIFT-F4}'), ('expect', 'Edit the file'), ('type', '{CTRL-E}{CTRL-E}'), ('expect', ' ZIP:C:\\WORK\\a.zip\\readme.txt'),
             ('type', '{ESC}'))
    assert case.read('new.txt') == b'x' + TEXT
    assert not list(case.vc.glob('VC.0*')), 'a temporary directory is left'


@test({'DIRINFO': b'about this directory\r\n'})
def info_after_archive(case):
    """F4 in the Info panel edits DIRINFO, also after a file in an archive was viewed."""
    archive(case)
    case.run(*ENTER_ARCHIVE, ('type', '{F3}'), ('expect', 'View: '), ('type', '{ESC}'), ('expect', '10Quit'), ('type', '{CTRL-PGUP}'),
             PAUSE, ('type', '{CTRL-L}'), ('expect', 'about this'), ('type', '{TAB}{F4}'), PAUSE, ('expect', 'Edit: dirinfo'),
             ('type', 'x{F2}'), PAUSE, ('type', '{ESC}'), ('wait', '1000'), ('type', '{TAB}'))
    assert case.read('DIRINFO') == b'xabout this directory\r\n'


@test()
def info_in_archive(case):
    """F4 in the Info panel, for DIRINFO in an archive: F2 asks for a name, as the extracted file does not last."""
    archive(case, 'DIRINFO', b'about this archive\r\n')
    case.run(('type', '{END}'), PAUSE, ('type', '{ENTER}'), ('expect', 'dirinfo'), ('type', '{CTRL-L}'), ('expect', 'about this archive'),
             ('type', '{TAB}{F4}'), PAUSE, ('expect', 'Edit: '), ('type', 'x{F2}'), ('expect', 'Save this file as'),
             ('type', 'c:\\work\\new.txt{ENTER}'), ('wait', '1000'), ('type', '{ESC}'), ('wait', '1000'),
             ('expect', 'about this archive'), ('type', '{TAB}'))
    assert case.read('new.txt') == b'xabout this archive\r\n'


@test()
def cancel_from_archive(case):
    """A file that is too large, and Cancel: the extracted file does not stay."""
    archive(case, text=b'0123456789abcde\n' * 50000)
    case.run(*ENTER_ARCHIVE, ('type', '{F4}'), ('expect', 'is too large for Edit.'), ('type', '{RIGHT}{ENTER}'), ('wait', '1000'),
             ('expect', '10Quit'))
    assert not list(case.vc.glob('VC.0*')), 'a temporary directory is left'


@test()
def view_info_in_archive(case):
    """DIRINFO in an archive that is too large to edit: the viewer finds the extracted file."""
    archive(case, 'DIRINFO', b'0123456789abcde\n' * 50000)
    case.run(('type', '{END}'), PAUSE, ('type', '{ENTER}'), ('expect', 'dirinfo'), ('type', '{CTRL-L}'), ('expect', '0123456789abcde'),
             ('type', '{TAB}{F4}'), ('expect', 'is too large for Edit.'), ('type', '{ENTER}'), ('expect', 'View: '),
             ('expect', '800,000'), ('type', '{ESC}'), ('wait', '1500'), ('type', '{TAB}'))


@test({})
def cancel_new_info(case):
    """F4 in the Info panel without DIRINFO, and Cancel: the title of the editor goes."""
    out = case.run(('type', '{CTRL-L}'), ('expect', 'information file is absent'), ('type', '{TAB}{F4}'), ('expect', 'New-file'),
                   ('screen', 'box'), ('type', '{RIGHT}{ENTER}'), ('wait', '1000'), ('screen', 'after'), ('type', '{TAB}'))
    assert 'Edit: ' in out.split('SCREEN after')[0] and 'Edit: ' not in out.split('SCREEN after')[1]


@test()
def save_and_leave_archive(case):
    """After the question for a name, VC leaves the editor."""
    archive(case)
    case.run(*ENTER_ARCHIVE, ('type', '{F4}'), ('expect', 'Edit: readme.txt'), ('type', 'x{ESC}'), ('expect', "You've made changes"),
             ('type', '{ENTER}'), ('expect', 'Save this file as'), ('type', 'c:\\work\\new.txt{ENTER}'), ('expect', '10Quit'))
    assert case.read('new.txt') == b'x' + TEXT


@test()
def save_as_empty_name(case):
    """Nothing is saved, and the file keeps its name."""
    edit(case, 'x{SHIFT-F2}', ('expect', 'Save this file as'), 'a{BACKSPACE}{ENTER}', PAUSE, *SAVE)
    assert case.read(NAME) == b'x' + TEXT


@test()
def save_as_console(case):
    """The text does not go to the screen, and is not taken for saved."""
    edit(case, 'x{SHIFT-F2}', ('expect', 'Save this file as'), 'con{ENTER}', ('expect', 'There was an error writing the file'), '{ENTER}',
         PAUSE, '{ESC}', ('expect', "You've made changes"), '{RIGHT}{ENTER}')
    assert case.read(NAME) == TEXT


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
    edit(case, 'x{SHIFT-F2}', ('expect', 'Save this file as'), 'b:\\long file.txt{ENTER}', ('expect', 'There was an error writing the file'),
         '{ENTER}', PAUSE, '{SHIFT-F2}c:\\work\\rescued copy.txt{ENTER}', ('wait', '1500'), '{ESC}')
    assert case.read('rescued copy.txt') == b'x' + case.read(NAME)
    assert case.floppy_files() == []


@test({NAME: b'0123456789abcdef' * 24000})
def disk_full_old_file(case):
    """The same, but over a file that is there: it must stay as it was."""
    case.make_floppy()
    (case.base / 'old').write_bytes(b'old text' * 1000)
    machine.mtools('mcopy', '-i', case.floppy, case.base / 'old', '::OLD.TXT')
    edit(case, 'x{SHIFT-F2}', ('expect', 'Save this file as'), 'b:\\old.txt{ENTER}', ('expect', 'The following file exists'), '{ENTER}',
         ('expect', 'There was an error writing the file'), '{ENTER}', PAUSE, '{ESC}', ('expect', "You've made changes"), '{RIGHT}{ENTER}')
    assert machine.mtools('mtype', '-i', case.floppy, '::OLD.TXT') == b'old text' * 1000


@test({NAME: TEXT, 'OTHER.ZZZ': b'other'})
def save_as_old_file(case):
    """VC asks before it writes over another file, and after Cancel F2 saves to the file that is edited."""
    save = ('expect', 'Save this file as'), 'other.zzz{ENTER}', ('expect', 'The following file exists')
    edit(case, 'x{SHIFT-F2}', *save, '{RIGHT}{ENTER}', PAUSE, *SAVE)
    assert case.read('OTHER.ZZZ') == b'other' and case.read(NAME) == b'x' + TEXT
    edit(case, 'y{SHIFT-F2}', *save, '{ENTER}', PAUSE, '{ESC}')
    assert case.read('OTHER.ZZZ') == b'yx' + TEXT and case.read(NAME) == b'x' + TEXT


@test()
def paste_and_leave(case):
    """Text that ^U brings back is a change."""
    edit(case, '{CTRL-T}{F2}', PAUSE, '{END}{CTRL-U}{ESC}', ('expect', "You've made changes"), '{ENTER}')
    assert case.read(NAME) == b' linefirst\r\nsecond line\r\nthird line\r\n', case.read(NAME)


FAR = b'0123456789' * 800 + b'abc' + b'0123456789' * 400 + b'\r\nnext abc\r\n'


@test({NAME: FAR})
def search_in_long_line(case):
    """The cursor cannot go to a place behind the buffer, but the next search starts there."""
    edit(case, '{F7}', ('expect', 'Search for the string'), 'abc{ENTER}', PAUSE, '{SHIFT-F7}', PAUSE, '!', *SAVE)
    assert case.read(NAME) == FAR.replace(b'next abc', b'next abc!'), [m.start() for m in re.finditer(b'!', case.read(NAME))]


def session(case, switches, mode):
    """Edit, run a command, and edit again, with the state saved in this way."""
    out = case.run(*OPEN, ('type', 'x{F2}'), PAUSE, ('type', '{ESC}'), PAUSE, ('screen', 'mode'), ('type', 'echo y > made.txt{ENTER}'),
                   ('wait', '1500'), ('expect', 'made.txt'), ('type', '{HOME}{DOWN}{DOWN}{F4}'), ('expect', 'Edit: made.txt'),
                   ('type', 'z{F2}'), PAUSE, ('type', '{ESC}'), PAUSE, ('expect', '10Quit'), switches=switches)
    assert (mode in out) if mode else ('Using' not in out)
    assert case.read(NAME) == b'x' + TEXT
    assert case.read('MADE.TXT') == b'zy \r\n'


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
    edit(case, 'x', *SAVE, long_names=False)
    assert case.read('SHORT.TXT') == b'x' + TEXT
