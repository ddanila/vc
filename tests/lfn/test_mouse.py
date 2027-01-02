"""The mouse, with MOUSE.COM of ddanila/msdos."""

PAUSE = ('wait', '500')
MOUSE = 'a:\\mouse{ENTER}'
NAME = 'A long name.txt'
FILES = {NAME: b'first line\r\nsecond line\r\nthird line\r\n', 'Second long name.txt': b'2'}


def panel(case):
    """A click selects a file."""
    case.run(('click', ('Second', 2)), PAUSE, ('type', '{F3}'), ('expect', 'Second long name.txt '), ('type', '{ESC}'), PAUSE, before=MOUSE)


TESTS = [(panel, FILES, [])]
