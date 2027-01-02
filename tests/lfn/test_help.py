"""Help: the right topic from every place, and the way through all of them."""
import re

import machine

PAUSE = ('wait', '500')
COPY = 'The Copy command allows you'
SEARCH = 'This command searches the current'
FILES = {'A long name.txt': b'hello\r\n'}


def topics():
    """(line in the index, first line) of every topic, without the marks."""
    text = (machine.ROOT / 'versions/4.99/VCHELP.TXT').read_text(encoding='utf-8')
    found = []
    for topic in text.split('=== ')[1:]:
        name, first = topic.split('\n')[:2]
        found.append((re.sub(r'\{\d+\}', '', name).strip(), re.sub(r'\{.*|\^.', '', first).strip().split('  ')[0]))
    return found


def panels(case):
    """From the panels to the index, and to the first topic, which is long."""
    out = case.run(('type', '{F1}'), ('expect', 'Enter Open'), ('type', '{ENTER}'), ('expect', 'Vsevolod V. Volkov.'), ('screen', 'help'),
                   ('type', '{PGDN}{PGDN}{PGDN}{PGDN}'), ('expect', 'Special thanks to John Socha'), ('type', '{ESC}'), PAUSE,
                   ('expect', '10Quit'))
    assert ' Next ' in out and ' Index ' in out


def index(case):
    """To the index, down to a topic, open it, and back with the cursor on it."""
    out = case.run(('type', '{F1}'), ('expect', 'Enter Open'), ('type', '{DOWN}{ENTER}'), ('expect', 'Panels on/off'),
                   ('type', '{BACKSPACE}{END}'), PAUSE, ('screen', 'end'), ('type', '{ENTER}'), ('expect', 'set vc=c:\\progs\\vc'),
                   ('type', '{ESC}'), PAUSE)
    assert 'VC Environment variable' in out and 'About the Commander' not in out.split('SCREEN end')[1]


def dialogs(case):
    """In a dialog, in a menu, in the viewer and in the editor."""
    case.run(('type', '{F7}'), ('expect', 'Create the directory'), ('type', 'New dir{F1}'), ('expect', 'allows  you  to  create  directories'),
             ('type', '{ESC}'), PAUSE, ('type', 'ectory{ENTER}'), PAUSE,
             ('type', '{HOME}{DOWN}{F3}'), ('expect', 'View: A long'), ('type', '{F1}'), ('expect', 'View (1/2)'), ('type', '{ESC}'),
             PAUSE, ('type', '{ESC}'), PAUSE,
             ('type', '{F4}'), ('expect', 'Edit: A long'), ('type', 'x{F1}'), ('expect', 'Edit (1/2)'), ('type', '{ESC}'), PAUSE,
             ('type', 'y{F2}'), PAUSE, ('type', '{ESC}'), PAUSE,
             ('type', '{F9}{LEFT}{DOWN}g'), ('expect', 'General options'), ('type', '{F1}'), ('expect', 'Quick execute commands'),
             ('type', '{ESC}'), PAUSE, ('type', '{ESC}'), PAUSE)
    assert case.read('A long name.txt') == b'xyhello\r\n'
    assert 'New directory' in case.names()


def everything(case):
    """All topics in turn, and round to the first one."""
    steps = [('type', '{F1}'), ('expect', 'Enter Open'), ('type', '{ENTER}')]
    for _, first in topics():
        steps += [('expect', first), ('type', '{RIGHT}')]
    case.run(*steps, ('expect', topics()[0][1]), ('type', '{END}{PGUP}{PGDN}{HOME}{LEFT}'), ('expect', topics()[-1][1]), ('type', '{ESC}'), PAUSE)


def missing(case):
    (case.vc / 'VC.HLP').unlink()
    case.run(('type', '{F1}'), ('expect', "Can't read the help file"), ('type', '{ENTER}'), PAUSE)


def other_version(case):
    data = (machine.ROOT / 'tests/fixtures/VC.HLP').read_bytes()
    (case.vc / 'VC.HLP').write_bytes(data)
    case.run(('type', '{F1}'), ('expect', "Can't read the help file"), ('type', '{ENTER}'), PAUSE)


def topic_after_another_window(case):
    """The topic is the one of the dialog again when a window over it was closed."""
    case.run(('type', '{END}{F5}'), ('expect', 'Copy "'), ('type', '{F10}'), *TREE, PAUSE, ('type', '{ESC}'), PAUSE,
             ('type', '{F1}'), ('expect', COPY), ('type', '{ESC}'), PAUSE, ('type', '{ESC}'), PAUSE,
             *FIND, ('type', '{F3}'), ('expect', 'View: '), ('type', '{ESC}'), PAUSE,
             ('type', '{F1}'), ('expect', SEARCH), ('type', '{ESC}'), PAUSE, ('type', '{F10}'), PAUSE)


def many_windows(case):
    """Find file, the viewer and help on 50 lines: all fit, and the screen of DOS stays as it was."""
    out = case.run(('type', '{ALT-F9}'), ('wait', '1500'), ('type', '{CTRL-O}'), PAUSE, ('screen', 'before'), ('type', '{CTRL-O}'), PAUSE,
                   *FIND, ('type', '{F3}'), ('expect', 'View: '), ('type', '{F1}'), ('expect', 'View (1/2)'), ('type', '{ESC}'), PAUSE,
                   ('type', '{ESC}'), PAUSE, ('type', '{F10}'), PAUSE, ('type', '{CTRL-O}'), PAUSE, ('screen', 'after'),
                   ('type', '{CTRL-O}'), PAUSE)
    before, after = (re.split(r'^(?!\|)', part, flags=re.MULTILINE)[0] for part in re.split(r'SCREEN \w+\n', out)[1:3])
    assert before.count('\n') == 50 and before == after


def during_search(case):
    """Find file waits while help is on the screen, and goes on after it."""
    out = case.run(('type', '{ALT-F7}'), ('expect', 'Containing'), ('type', '*.*{TAB}not there{ENTER}{F1}'), ('expect', SEARCH),
                   ('screen', 'early'), ('wait', '3000'), ('screen', 'late'), ('type', '{ESC}'), ('expect', '0 files and 0 directories'),
                   ('type', '{F10}'), PAUSE)
    early, late = re.split(r'SCREEN \w+\n', out)[1:3]
    assert early == late[:len(early)]


# Esc only stops the reading of the tree: wait for its end.
TREE = [('expect', 'Choose Directory'), ('expect', '└─ WORK'), ('expect', '║ C:\\WORK '), ('expect', 'Speed search:')]
FIND = [('type', '{ALT-F7}'), ('expect', 'Containing'), ('type', 'A long*{ENTER}'), ('expect', '1 file and 0 directories')]
TESTS = [(test, FILES, []) for test in (panels, index, dialogs, everything, missing, other_version, topic_after_another_window, many_windows)]
TESTS.append((during_search, {'Big file %d.bin' % i: bytes(1 << 20) for i in range(8)}, []))
