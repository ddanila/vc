"""Editing the menu and extension files from the pull-down menu."""

PAUSE = ('wait', '600')
FILES = {'TEST.QQQ': b'data'}
MENU, EXTENSION = '{F9}{LEFT}{LEFT}{DOWN}m', '{F9}{LEFT}{DOWN}x'


def main_menu(case):
    case.run(('type', MENU), ('expect', 'or a local user menu?'), ('type', '{ENTER}'), ('expect', '\\VC.MNU'),
             ('expect', 'User Menu Help'), ('expect', "' comment       Comment line"), ('expect', '!:   Drive letter'),
             ('type', 'a: Hello there{ENTER} echo menu > menu.txt{ENTER}{F2}'), PAUSE, ('type', '{ESC}'), PAUSE, ('type', '{F2}'),
             ('expect', 'A  Hello there'), ('type', 'a'), ('wait', '1500'))
    assert (case.vc / 'VC.MNU').read_bytes() == b'a: Hello there\r\n echo menu > menu.txt\r\n'
    assert case.read('MENU.TXT') == b'menu \r\n'


def local_menu(case):
    case.run(('type', MENU), ('expect', 'or a local user menu?'), ('type', '{RIGHT}{ENTER}'), ('expect', 'User Menu Help'),
             ('type', 'a: Local menu{ENTER} dir{ENTER}{F2}'), PAUSE, ('type', '{ESC}'), PAUSE, ('type', '{F2}'),
             ('expect', 'A  Local menu'), ('type', '{ESC}'), PAUSE)
    assert case.read('VC.MNU') == b'a: Local menu\r\n dir\r\n'


def extension_file(case):
    """A changed main extension file works at once, without a restart."""
    (case.vc / 'VC.EXT').write_bytes(b'qqq: echo OLDOLDOLD !.!\r\n')
    case.run(('type', '{DOWN}{ENTER}'), ('expect', 'OLDOLDOLD test.qqq'), ('type', EXTENSION), ('expect', 'or a local extension file?'),
             ('type', '{ENTER}'), ('expect', 'Extension File Help'), ('expect', 'Any DOS command'),
             ('type', '{RIGHT}' * 10 + '{CTRL-T}NEW{F2}'), PAUSE, ('type', '{ESC}'), PAUSE, ('type', '{ENTER}'), ('expect', 'NEW test.qqq'))
    assert (case.vc / 'VC.EXT').read_bytes() == b'qqq: echo NEW !.!\r\n'


def extension_file_with_comments(case):
    """VC keeps no comments, empty lines and indents in memory: they need no room."""
    text = b"' This line is a comment\r\n\r\nqqq: echo OLDOLDOLD !.!\r\n' Another one\r\nzzz:\r\n      echo zzz\r\n"
    (case.vc / 'VC.EXT').write_bytes(text)
    case.run(('type', EXTENSION), ('expect', 'or a local extension file?'), ('type', '{ENTER}'), ('expect', 'Extension File Help'),
             ('type', '{DOWN}{DOWN}' + '{RIGHT}' * 10 + '{CTRL-T}NEW{F2}'), PAUSE, ('type', '{ESC}'), PAUSE, ('type', '{DOWN}{ENTER}'),
             ('expect', 'NEW test.qqq'))
    assert (case.vc / 'VC.EXT').read_bytes() == text.replace(b'OLDOLDOLD ', b'NEW ')


def longer_extension_file(case):
    """More than the old one has room for: VC says so, and goes on with the old one."""
    (case.vc / 'VC.EXT').write_bytes(b'qqq: echo OLD !.!\r\n')
    case.run(('type', EXTENSION), ('expect', 'or a local extension file?'), ('type', '{ENTER}'), ('expect', 'Extension File Help'),
             ('type', 'txt: echo a longer file{ENTER}{F2}'), ('expect', 'It will be used when VC is started again.'), ('type', '{ENTER}'),
             PAUSE, ('type', '{ESC}'), PAUSE, ('type', '{DOWN}{ENTER}'), ('expect', 'OLD test.qqq'))



def history(case):
    """The names of files edited before stay in the list."""
    (case.work / 'Another long name.txt').write_bytes(b'x')
    case.run(('type', '{SHIFT-F4}'), ('expect', 'Edit the file'), ('type', 'another long name.txt{ENTER}'), ('expect', 'Edit: another'),
             ('type', '{ESC}'), PAUSE, ('type', MENU), ('expect', 'or a local user menu?'), ('type', '{RIGHT}{ENTER}'),
             ('expect', 'User Menu Help'), ('type', '{ESC}'), PAUSE, ('type', '{SHIFT-F4}'), ('expect', 'Edit the file'),
             ('type', '{CTRL-E}'), ('expect', ' another long name.txt'), ('type', '{ESC}'), PAUSE)


def arguments(case):
    """The ! and % arguments, as the help describes them."""
    (case.vc / 'VC.MNU').write_bytes(b'a: Names\r\n'
                                     b' echo [!.!] [!~.!] [!!] [%.%] [%:] [%%] > C:\\OUT.TXT\r\n'
                                     b' copy !@ C:\\LONG.TXT\r\n')
    (case.vc / 'VC.EXT').write_bytes(b'txt: echo [!~.!] [%.%] [%%] > C:\\EXT.TXT\r\n')
    case.run(('type', '{CTRL-F1}'), PAUSE, ('type', '{TAB}{END}{TAB}{DOWN}{F2}'), ('expect', 'A  Names'), ('type', 'a'), ('wait', '2500'),
             ('type', '{ENTER}'), ('wait', '1500'))
    c = case.work.parent
    assert (c / 'OUT.TXT').read_bytes().strip() == b'[A long name.txt] [alongn~1.txt] [!] [other.zzz] [C:] [%]'
    assert (c / 'LONG.TXT').read_bytes() == b'A long name.txt\r\n'
    assert (c / 'EXT.TXT').read_bytes().strip() == b'[alongn~1.txt] [other.zzz] [%]'


TESTS = [(test, FILES, []) for test in (main_menu, local_menu, extension_file, extension_file_with_comments, longer_extension_file, history)]
TESTS.append((arguments, {'A long name.txt': b'x', 'OTHER.ZZZ': b'x'}, []))
