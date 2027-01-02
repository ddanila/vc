"""The ZIP file of the release, unpacked and used as it comes."""
import re
import zipfile

import machine

PAUSE = ('wait', '600')
FILES = {'A long name.txt': b'hello\r\n', 'Second long name.txt': b'2'}


def unpack(case):
    for file in case.vc.iterdir():
        file.unlink()
    with zipfile.ZipFile(machine.PACKAGE) as archive:
        archive.extractall(case.vc)


def start(case):
    """No complaints at the start, both panels, no old notices, help."""
    unpack(case)
    out = case.run(('screen', 'panels'), ('type', '{CTRL-O}'), PAUSE, ('screen', 'start'), ('type', '{CTRL-O}'), PAUSE,
                   ('type', '{F1}'), ('expect', 'About the Commander'), ('type', '{ESC}'), PAUSE)
    panels, start = out.split('SCREEN start')
    assert panels.count('Name') >= 4, 'not both panels'
    assert 'Version 4.99.10' in start, start
    for word in 'alpha', 'TEST VERSION', "Can't", 'VC.INI':
        assert word not in start, word


def settings(case):
    """VC writes VC.INI as it is in the package."""
    unpack(case)
    before = (case.vc / 'VC.INI').read_bytes()
    case.run(('type', '{SHIFT-F9}'), ('expect', 'Save the current setup'), ('type', '{ENTER}'), PAUSE, directory='c:\\')
    assert (case.vc / 'VC.INI').read_bytes() == before


def lost_drive(case):
    """Paths in VC.INI on a drive that is not there: the current drive instead."""
    unpack(case)
    data = (case.vc / 'VC.INI').read_bytes()
    assert data.count(b'C:\\') == 2
    data = data[:-2].replace(b'C:\\', b'Q:\\')
    (case.vc / 'VC.INI').write_bytes(data + (sum(data) & 0xffff).to_bytes(2, 'little'))
    out = case.run(('screen', 'start'), ('type', '{TAB}{F7}'), ('expect', 'Create the directory'), ('type', 'Made here{ENTER}'), PAUSE)
    assert 'Insert diskette' not in out
    assert (case.work.parent / 'Made here').is_dir()


def menus(case):
    """The menu, both submenus, and the way back."""
    unpack(case)
    case.run(('type', '{F2}'), ('expect', 'Memory in use'), ('type', '{F1}'), ('expect', 'Pack selected files with LHA'),
             ('type', '{F10}'), ('expect', 'Format floppy disk'), ('type', '{F2}'), ('expect', 'Format A: 720 K'),
             ('type', '{F10}'), ('expect', 'Memory in use'), ('type', '{F3}'), ('expect', 'Modules using memory below 1 MB'),
             ('expect', 'Press any key'), ('type', ' '), ('expect', '10Quit'))


def archives(case):
    """Packers get short names. They are not here: batch files write down
    what they get."""
    unpack(case)
    for name in 'pkzip', 'arj', 'lha':
        (case.work / (name + '.bat')).write_bytes(b'@echo off\r\necho %%1 %%2 %%3 %%4>%s.out\r\n' % name.encode())
    steps = []
    for key in 'zal':
        steps += [('type', '{F2}'), ('expect', 'Memory in use'), ('type', '{F1}'), ('expect', 'Pack selected files with LHA'),
                  ('type', key), ('wait', '1500')]
    case.run(('type', '{DOWN}'), *steps)
    for name, command in ('pkzip', r'-rp ALONGN~1\.zip @(\S+)'), ('arj', r'a -r ALONGN~1 !(\S+)'), ('lha', r'a -rx ALONGN~1 @(\S+)'):
        got = case.read(name.upper() + '.OUT').decode()
        assert re.fullmatch(command + r'\s*', got, re.I), got


def view_and_edit(case):
    """The files for F3 and F4 leave these keys to the viewer and the editor."""
    unpack(case)
    case.run(('type', '{DOWN}{F3}'), ('expect', 'View: A long'), ('type', '{ESC}'), PAUSE,
             ('type', '{F4}'), ('expect', 'Edit: A long'), ('type', 'x{F2}'), PAUSE, ('type', '{ESC}'), PAUSE)
    assert case.read('A long name.txt') == b'xhello\r\n'


def own_programs(case):
    """The samples for F3 and F4 work when the ' is taken away, as the files say."""
    unpack(case)
    for name in 'VCVIEW.EXT', 'VCEDIT.EXT':
        text = re.sub(br"^'(.*:\t)", br'\1', (case.vc / name).read_bytes(), flags=re.MULTILINE)
        for program in b'dbview.exe', br'c:\tools\paint.exe', b'edit':
            text = text.replace(b'\t' + program, b'\tc:\\vc\\show')
        (case.vc / name).write_bytes(text)
    (case.vc / 'SHOW.BAT').write_bytes(b'@echo %1>>c:\\show.out\r\n')
    case.run(('type', '{END}{F3}'), ('wait', '1500'), ('type', '{F4}'), ('wait', '1500'))
    got = (case.work.parent / 'SHOW.OUT').read_text().lower().split()
    assert got == [r'c:\work\one.dbf'] * 2, got


def zip_panel(case):
    """A ZIP file opens as a panel; others go to the programs of VC.EXT."""
    unpack(case)
    with zipfile.ZipFile(case.work / 'TEST.ZIP', 'w') as archive:
        archive.writestr('INSIDE.TXT', 'text')
    (case.work / 'ARJ.BAT').write_bytes(b'@echo %1 %2 %3>arj.out\r\n')
    (case.work / 'TEST.ARJ').write_bytes(b'')
    case.run(('type', '{END}{ENTER}'), ('expect', 'inside.txt'), ('type', '{HOME}{ENTER}'), ('expect', 'test.arj'),
             ('type', '{HOME}{END}{UP}{ENTER}'), ('wait', '1500'))
    assert case.read('ARJ.OUT').lower().split() == [b'x', b'-v', b'test.arj'], case.read('ARJ.OUT')


TESTS = [(test, FILES, []) for test in (start, settings, lost_drive, menus, archives, view_and_edit, zip_panel)]
TESTS.append((own_programs, {'ONE.DBF': b''}, []))
