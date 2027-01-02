"""Long names are on, but DOS or its COMMAND.COM does not know them."""
import zipfile

PAUSE = ('wait', '700')
BATCH = b'@echo done>made.txt\r\n'


def plain_dos(case):
    """Without long names in DOS, names and extensions are in columns."""
    out = case.run(('screen', 'panel'), long_names=False)
    assert 'readme   txt' in out and 'a        b' in out, 'not in columns'


def long_names_in_zip(case):
    """A ZIP file has long names, also where DOS has none."""
    with zipfile.ZipFile(case.work / 'TEST.ZIP', 'w') as archive:
        archive.writestr('Long inside.txt', 'text')
    case.run(('type', '{END}{ENTER}'), ('expect', 'Long inside'), ('type', '{HOME}{ENTER}'), ('expect', 'test     zip'), long_names=False)


def run_batch(case):
    """Enter runs a file with a long name."""
    case.run(('type', '{DOWN}{ENTER}'), ('wait', '1500'))
    assert case.read('MADE.TXT').strip() == b'done'


def run_plain_batch(case):
    case.run(('type', '{DOWN}{ENTER}'), ('wait', '1500'), long_names=False)
    assert case.read('MADE.TXT').strip() == b'done'


TESTS = [
    (plain_dos, {'README.TXT': b'1', 'A.B': b'2'}, []),
    (long_names_in_zip, {}, []),
    (run_batch, {'My long batch.bat': BATCH}, []),
    (run_plain_batch, {'SHORT.BAT': BATCH}, []),
]
