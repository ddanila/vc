"""Long names in everything the panels do with files."""

FILES = {'A long name.txt': b'hello\r\n', 'Second file with a long name.text': b'two\r\n', 'SHORT.TXT': b's'}
PAUSE = ('wait', '700')


def panel(case):
    out = case.run(('screen', 'panel'))
    for name in ('A long name', 'Folder with', 'Second file'):
        assert name in out, name


def toggle(case):
    out = case.run(('type', '{CTRL-N}'), PAUSE, ('screen', 'short'))
    assert 'alongn~1' in out.lower()


def view(case):
    case.run(('type', '{DOWN}{F3}'), ('expect', 'A long name.txt '), ('expect', 'hello'), ('type', '{ESC}'), PAUSE)


def copy(case):
    case.run(('type', '{DOWN}{F5}'), ('expect', 'Copy "A long name.txt" to'), ('type', 'New long copy.txt{ENTER}'), PAUSE)
    assert case.read('New long copy.txt') == case.read('A long name.txt') == b'hello\r\n'


def rename(case):
    case.run(('type', '{DOWN}{F6}'), ('expect', 'Rename or move'), ('type', 'Renamed to long.txt{ENTER}'), PAUSE)
    assert case.read('Renamed to long.txt') == b'hello\r\n'
    assert 'A long name.txt' not in case.names()


def delete(case):
    case.run(('type', '{DOWN}{F8}'), ('expect', 'Do you wish to delete'), ('type', '{ENTER}'), PAUSE)
    assert case.names() == ['Folder with spaces', 'SHORT.TXT', 'Second file with a long name.text']


def make_directory(case):
    case.run(('type', '{F7}'), ('expect', 'Make directory'), ('type', 'Another long folder{ENTER}'), PAUSE)
    assert (case.work / 'Another long folder').is_dir()


def enter_directory(case):
    case.run(('type', '{DOWN}{DOWN}{ENTER}'), ('expect', 'C:\\WORK\\Folder with spaces>'),
             ('type', '{F7}'), ('expect', 'Make directory'), ('type', 'Made inside{ENTER}'), PAUSE)
    assert (case.work / 'Folder with spaces/Made inside').is_dir()


def find(case):
    case.run(('type', '{ALT-F7}'), ('expect', 'Containing'), ('type', 'Second*{ENTER}'), ('expect', '1 file and 0 directories'),
             ('type', '{F10}'), PAUSE)


def find_text(case):
    case.run(('type', '{ALT-F7}'), ('expect', 'Containing'), ('type', '*.*{TAB}hello{ENTER}'), ('expect', '1 file and 0 directories'),
             ('type', '{F10}'), PAUSE)


def run_command(case):
    """The state survives a command: the panels come back where they were."""
    case.run(('type', '{DOWN}{DOWN}{ENTER}'), ('expect', 'Folder with spaces>'), ('type', 'echo x > made.txt{ENTER}'), ('wait', '1500'),
             # After cls the key bar can only come from the redrawn screen of VC.
             ('type', 'cls{ENTER}'), ('wait', '1500'), ('expect', '10Quit'), ('expect', 'C:\\WORK\\Folder with spaces>'))
    assert [name.lower() for name in case.names('Folder with spaces')] == ['made.txt']


def setup_file(case):
    """Save the setup with long names off and start again."""
    case.run(('type', '{CTRL-N}{SHIFT-F9}'), ('expect', 'Save the current setup as'), ('type', '{ENTER}'), ('wait', '1000'),
             ('type', '{F10}'), PAUSE, ('type', '{ENTER}'), PAUSE, ('type', 'cls{ENTER}c:\\vc\\vc{ENTER}'), ('expect', '10Quit'), PAUSE,
             ('expect', 'alongn~1 txt'))


def setup_file_on_c(case):
    """The first setup file, where DOSLFN answers for the file that is not there yet."""
    case.run(('type', 'cls{ENTER}md c:\\new{ENTER}copy h:\\vc\\*.* c:\\new{ENTER}c:\\new\\vc{ENTER}'), ('expect', '10Quit'), PAUSE,
             ('type', '{SHIFT-F9}'), ('expect', 'Save the current setup as'), ('type', '{ENTER}'), ('wait', '1000'),
             ('type', 'copy c:\\new\\vc.ini h:\\work\\saved.ini{ENTER}'), ('wait', '1500'), start=False)
    assert 'SAVED.INI' in [name.upper() for name in case.names()]


def tree_on_c(case):
    """The file with the tree is made in the root directory."""
    case.run(('type', '{F9}{DOWN}'), ('expect', 'Tree'), ('type', 't'), ('wait', '2500'), ('screen', 'tree'), ('type', '{F10}'), PAUSE,
             ('type', '{ENTER}'), PAUSE, ('type', 'cls{ENTER}dir c:\\treeinfo.* /a /b > h:\\work\\made.txt{ENTER}echo all is{SPACE}well{ENTER}'),
             ('expect', 'all is well'), directory='c:\\dos71', finish=False)
    files = {name.upper(): name for name in case.names()}
    assert b'TREEINFO' in case.read(files['MADE.TXT']).upper()


def tree(case):
    """The tree in a panel, through the menu; then into a directory with it."""
    case.run(('type', '{F9}{DOWN}'), ('expect', 'Tree'), ('type', 't'), ('wait', '1500'), ('screen', 'tree'),
             ('expect', 'Folder with spaces'), ('type', '{DOWN}{ENTER}'), PAUSE, ('expect', 'C:\\WORK\\Folder with spaces>'))


TESTS = [(test, FILES, ['Folder with spaces']) for test in (panel, toggle, view, copy, rename, delete, make_directory, enter_directory,
                                                            find, find_text, run_command, setup_file, setup_file_on_c, tree,
                                                            tree_on_c)]
