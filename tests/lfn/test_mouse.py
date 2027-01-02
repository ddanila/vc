"""The mouse, with MOUSE.COM of ddanila/msdos."""

PAUSE = ('wait', '500')
MOUSE = 'a:\\mouse{ENTER}'
NAME = 'A long name.txt'
FILES = {NAME: b'first line\r\nsecond line\r\nthird line\r\n', 'Second long name.txt': b'2'}


def panel(case):
    """A click selects a file."""
    case.run(('click', ('Second', 2)), PAUSE, ('type', '{F3}'), ('expect', 'Second long name.txt '), ('type', '{ESC}'), PAUSE, before=MOUSE)


def editor(case):
    """A click moves the cursor."""
    case.run(('type', '{DOWN}{F4}'), ('expect', 'Edit: '), ('expect', 'third line'), ('click', ('second line', 7)), PAUSE, ('type', 'X{F2}'),
             PAUSE, ('type', '{ESC}'), PAUSE, ('expect', '10Quit'), before=MOUSE)
    assert case.read(NAME) == FILES[NAME].replace(b'second line', b'second Xline'), case.read(NAME)


def help(case):
    """A click selects a topic, the next one opens it, and one outside closes help."""
    out = case.run(('type', '{F1}'), ('expect', 'Enter Open'), ('click', ('Keyboard reference', 3)), PAUSE,
                   ('click', ('Keyboard reference', 3)), ('expect', 'Panels on/off'), ('click', ('a:\\mouse', 0)), PAUSE,
                   ('screen', 'after help'), before=MOUSE)
    assert 'Panels on/off' not in out and '2Menu' in out


TESTS = [(test, FILES, []) for test in (panel, editor, help)]
