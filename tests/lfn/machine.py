"""MS-DOS 7.1 with long file names, run without a window by neo-dos.

Every Case has a machine of its own: a copy of the installed disk as C:, and
a folder of the host as H:, with Volkov Commander in H:\\VC and the files of
the test in H:\\WORK. The files are checked on the host, byte for byte.

    NEO_TEST      the program neo-test, by default ../neo-dos/build/neo-test
    NEODOS_DISK   the disk with MS-DOS, by default ~/.msdos/c.vhd; never written
"""
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
NEO_TEST = Path(os.environ.get('NEO_TEST', ROOT.parent / 'neo-dos/build/neo-test'))
DISK = Path(os.environ.get('NEODOS_DISK', Path.home() / '.msdos/c.vhd'))
BUILD = ROOT / 'build/4.99.10'
PROMPT = 'Now you are in MS-DOS 7.10 prompt'


def missing():
    """What the tests need and this computer does not have."""
    return [str(path) for path in (NEO_TEST, DISK, BUILD / 'VC.COM', BUILD / 'VC.OVL') if not path.exists()]


class Case:
    def __init__(self, name, files=(), folders=()):
        self.name = name
        self.base = Path(tempfile.mkdtemp(prefix='vc-%s-' % name, dir=scratch()))
        self.work = self.base / 'share/WORK'
        self.work.mkdir(parents=True)
        self.vc = self.base / 'share/VC'
        self.vc.mkdir()
        for program in ('VC.COM', 'VC.OVL', 'VC.HLP'):
            if (BUILD / program).exists():
                shutil.copy(BUILD / program, self.vc)
        for folder in folders:
            (self.work / folder).mkdir(parents=True)
        for file, data in dict(files).items():
            (self.work / file).write_bytes(data)
        self.output = ''
        self.errors = ''
        self.floppy = None

    def run(self, *steps, start=True, finish=True, directory='h:\\work', before='', switches='', seconds=20):
        """Steps are (kind, text): type, expect, screen, wait. With start, VC is
        started and its panels are on the screen; with finish, it must quit to
        a prompt that works, which shows that memory is in order. `before` is
        typed before VC is started with `switches`."""
        disk = self.base / 'c.vhd'
        # A clone costs nothing on APFS.
        if subprocess.run(['cp', '-c', DISK, disk], capture_output=True).returncode:
            shutil.copy(DISK, disk)
        script = [('expect', PROMPT)]
        if start:
            script += [('type', 'cls{ENTER}%s%s{ENTER}cd %s{ENTER}h:\\vc\\vc%s{ENTER}' % (before, directory[:2], directory[2:], switches)),
                       ('expect', '10Quit')]
        script += steps
        if finish:
            script += [('type', '{F10}'), ('wait', '700'), ('type', '{ENTER}'), ('wait', '700'),
                       # The typed line must not contain the text we wait for.
                       ('type', 'set state=well{ENTER}cls{ENTER}mem /c > h:\\mem.txt{ENTER}echo all is{SPACE}%state%{ENTER}'),
                       ('expect', 'all is well')]
        command = [str(NEO_TEST), '--boot', 'C', '--seconds', str(seconds), '--disk', str(disk), '--share', str(self.base / 'share')]
        if self.floppy:
            command += ['--floppy', str(self.floppy)]
        for kind, text in script:
            command += ['--' + kind, str(text)]
        try:
            result = subprocess.run(command, capture_output=True, text=True, errors='replace', timeout=170)
        except subprocess.TimeoutExpired as error:
            self.output += decode(error.stdout)
            self.errors += decode(error.stderr)
            raise AssertionError('no answer from neo-test in %d s' % error.timeout) from error
        self.output += result.stdout
        self.errors += result.stderr
        if result.returncode:
            raise AssertionError('the script failed')
        if finish:
            self.check_memory()
        return result.stdout

    def check_memory(self):
        """MEM could walk the memory blocks, and none of them belongs to VC."""
        files = [path for path in (self.base / 'share').iterdir() if path.name.lower() == 'mem.txt']
        assert files, 'mem /c wrote no file'
        report = files[0].read_text(encoding='cp437')
        assert 'largest executable program size' in report.lower(), 'mem /c failed: ' + report.strip()
        assert not re.search(r'^\s*VC\s', report, re.MULTILINE), 'VC is still in memory'

    def make_floppy(self):
        """An empty disk of 360K as A:."""
        self.floppy = self.base / 'a.img'
        subprocess.run(['mformat', '-C', '-f', '360', '-i', self.floppy, '::'], check=True)

    def floppy_files(self):
        result = subprocess.run(['mdir', '-b', '-i', self.floppy, '::'], capture_output=True, text=True)
        return result.stdout.split()

    def names(self, folder='.'):
        return sorted(path.name for path in (self.work / folder).iterdir())

    def read(self, file):
        return (self.work / file).read_bytes()

    def remove(self):
        shutil.rmtree(self.base, ignore_errors=True)


def decode(data):
    """The output in TimeoutExpired: None, or bytes even in text mode."""
    return data.decode(errors='replace') if isinstance(data, bytes) else data or ''


def scratch():
    folder = ROOT / 'build/lfn'
    folder.mkdir(parents=True, exist_ok=True)
    return folder
