"""Editing the menu and extension files from the pull-down menu."""

PAUSE = ('wait', '600')
FILES = {'TEST.QQQ': b'data'}
MENU, EXTENSION = '{F9}{LEFT}{LEFT}{DOWN}m', '{F9}{LEFT}{DOWN}x'


def main_menu(case):
    case.run(('type', MENU), ('expect', 'or a local user menu?'), ('type', '{ENTER}'), ('expect', 'Edit: H:\\VC\\VC.MNU'),
             ('expect', 'User Menu Help'), ('expect', "' comment       Comment line"), ('expect', '!:   Drive letter'),
             ('type', 'a: Hello there{ENTER} echo menu > menu.txt{ENTER}{F2}'), PAUSE, ('type', '{ESC}'), PAUSE, ('type', '{F2}'),
             ('expect', 'A  Hello there'), ('type', 'a'), ('wait', '1500'))
    assert (case.vc / 'VC.MNU').read_bytes() == b'a: Hello there\r\n echo menu > menu.txt\r\n'
    assert case.read('menu.txt') == b'menu \r\n'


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


def longer_extension_file(case):
    """More than the old one has room for: VC says so, and goes on with the old one."""
    (case.vc / 'VC.EXT').write_bytes(b'qqq: echo OLD !.!\r\n')
    case.run(('type', EXTENSION), ('expect', 'or a local extension file?'), ('type', '{ENTER}'), ('expect', 'Extension File Help'),
             ('type', 'txt: echo a longer file{ENTER}{F2}'), ('expect', 'It will be used when VC is started again.'), ('type', '{ENTER}'),
             PAUSE, ('type', '{ESC}'), PAUSE, ('type', '{DOWN}{ENTER}'), ('expect', 'OLD test.qqq'))


TESTS = [(test, FILES, []) for test in (main_menu, local_menu, extension_file, longer_extension_file)]
