"""Copies and moved files keep their dates, under their long names too."""
import os
import time

FILES = {'A long name.txt': b'hello'}
FOLDER = 'Folder with spaces'
INNER = 'Inner long file.txt'
OLD = ('2001-02-03', '4:05')


def age(case):
    """Make everything old."""
    (case.work / FOLDER / INNER).write_bytes(b'inside')
    old = time.mktime((2001, 2, 3, 4, 5, 6, 0, 0, -1))
    for path in case.work / FOLDER / INNER, case.work / FOLDER, case.work / 'A long name.txt':
        os.utime(path, (old, old))


def check(case, folder, *names):
    dates = case.dates(folder)
    for name in names:
        assert dates[name] == OLD, (name, dates)


def copy(case):
    age(case)
    case.run(('type', '{DOWN}{F5}'), ('expect', 'Copy "A long name.txt" to'), ('type', 'Copied long file.txt{ENTER}'), ('wait', '1000'))
    check(case, '', 'A long name.txt', 'Copied long file.txt')


def copy_directory(case):
    age(case)
    case.run(('type', '{DOWN}{DOWN}{F5}'), ('expect', 'Copy "Folder with spaces" to'), ('type', 'Copied long folder{ENTER}'), ('wait', '1500'))
    assert case.read('Copied long folder/' + INNER) == b'inside'
    check(case, '', FOLDER, 'Copied long folder')
    check(case, 'Copied long folder', INNER)


def rename_directory(case):
    age(case)
    case.run(('type', '{DOWN}{DOWN}{F6}'), ('expect', 'Rename or move'), ('type', 'Renamed long folder{ENTER}'), ('wait', '1000'))
    check(case, '', 'Renamed long folder')
    check(case, 'Renamed long folder', INNER)


TESTS = [(test, FILES, [FOLDER]) for test in (copy, copy_directory, rename_directory)]
