"""MS-DOS with long file names: ddanila/msdos and its LFN.EXE, in QEMU.

Every Case has a machine of its own. DOS starts from a copy of the floppy, and
C: is a new FAT16 disk with Volkov Commander in C:\\VC and the files of the
test in C:\\WORK. mtools writes and reads that disk, so what the tests compare
on the host does not depend on LFN.EXE.

    DOS_IMAGE    the floppy, `make extras-floppy` in ddanila/msdos; by default
                 the released one, which is downloaded once
"""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import time
import urllib.request

ROOT = Path(__file__).resolve().parents[2]
BUILD = Path(os.environ.get('VC_BUILD') or ROOT / 'build/4.99.10')
PACKAGE = ROOT / 'build/vc49910.zip'
IMAGE_URL = 'https://github.com/ddanila/msdos/releases/download/0.3/floppy-extras.img'
IMAGE_SHA256 = '2f1b5d714d47e219f884c053267012cb8ba3387bae1e7cc514d084fd95b582a2'
IMAGE = Path(os.environ.get('DOS_IMAGE') or ROOT / 'build/.cache/floppy-extras.img')

# The disk: one partition of 31 cylinders, 16 heads and 63 sectors.
CYLINDERS, HEADS, SECTORS = 31, 16, 63
PARTITION = SECTORS * 512

CONFIG = 'DEVICE=A:\\HIMEM.SYS /TESTMEM:OFF\r\nDOS=HIGH\r\nFILES=30\r\n'
AUTOEXEC = '@ECHO OFF\r\nPATH A:\\\r\nPROMPT $P$G\r\n%sC:\r\nECHO DOS is ready\r\n'
DONE = '@ECHO OFF\r\nCLS\r\nA:\\MEM /C > C:\\MEM.TXT\r\nECHO All is well\r\n'

KEYS = {' ': 'spc', '\\': 'backslash', '.': 'dot', ',': 'comma', '/': 'slash', '-': 'minus', '=': 'equal', ';': 'semicolon',
        "'": 'apostrophe', '[': 'bracket_left', ']': 'bracket_right', '`': 'grave_accent'}
SHIFTED = dict(zip('~!@#$%^&*()_+{}|:"<>?', "`1234567890-=[]\\;',./"))
NAMED = {'ENTER': 'ret', 'SPACE': 'spc', 'DEL': 'delete'}


def prepare():
    """Get the floppy, and stop if something is not here: a test that does not
    run must not look like one that passed."""
    missing = [tool for tool in ('qemu-system-i386', 'nasm', 'mcopy', 'mformat', 'mmd', 'mdir') if not shutil.which(tool)]
    missing += [str(path) for path in (BUILD / 'VC.COM', BUILD / 'VC.OVL', PACKAGE) if not path.exists()]
    if os.environ.get('DOS_IMAGE'):
        missing += [] if IMAGE.exists() else [str(IMAGE)]
    elif not IMAGE.exists() or checksum(IMAGE) != IMAGE_SHA256:
        download()
    if missing:
        raise SystemExit('the tests with long names need ' + ', '.join(missing))


def checksum(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def download():
    IMAGE.parent.mkdir(parents=True, exist_ok=True)
    partial = IMAGE.with_suffix('.tmp')
    with urllib.request.urlopen(IMAGE_URL, timeout=60) as source, open(partial, 'wb') as target:
        shutil.copyfileobj(source, target)
    if checksum(partial) != IMAGE_SHA256:
        raise SystemExit('%s: wrong checksum of %s' % (partial, IMAGE_URL))
    partial.replace(IMAGE)


def mtools(*command, **options):
    environment = dict(os.environ, MTOOLS_SKIP_CHECK='1')
    environment.pop('MTOOLS_NO_VFAT', None)
    return subprocess.run([str(part) for part in command], check=True, env=environment, stdout=subprocess.PIPE, **options).stdout


def strokes(text):
    """The keys for a text like 'Name{ENTER}{CTRL-PGDN}', each with its modifiers."""
    for token in re.findall(r'\{[^}]+\}|.', text):
        if len(token) > 1:
            *modifiers, key = token[1:-1].split('-')
            yield [modifier.lower() for modifier in modifiers] + [NAMED.get(key, key.lower())]
        elif token in SHIFTED or token.isupper():
            key = SHIFTED.get(token, token.lower())
            yield ['shift', KEYS.get(key, key)]
        else:
            yield [KEYS.get(token, token)]


class Machine:
    """QEMU, controlled with QMP on its standard input and output."""

    def __init__(self, folder, floppies):
        self.folder = folder
        drives = []
        for floppy in floppies:
            drives += ['-drive', 'if=floppy,format=raw,file=' + floppy]
        self.log = open(folder / 'qemu.log', 'w')
        self.process = subprocess.Popen(
            ['qemu-system-i386', '-display', 'none', '-serial', 'none', '-monitor', 'none', '-nic', 'none', '-m', '8', '-boot', 'a',
             *drives, '-drive', 'if=ide,format=raw,file=disk.img,cache=writethrough', '-qmp', 'stdio'],
            cwd=folder, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=self.log, universal_newlines=True)
        self.process.stdout.readline()    # the greeting
        self.command('qmp_capabilities')

    def command(self, name, **arguments):
        try:
            self.process.stdin.write(json.dumps({'execute': name, 'arguments': arguments}) + '\n')
            self.process.stdin.flush()
        except BrokenPipeError:
            pass    # the loop below reports it
        for line in self.process.stdout:
            answer = json.loads(line)
            if 'error' in answer:
                raise AssertionError('QEMU: %s' % answer['error'])
            if 'return' in answer:
                return
        raise AssertionError('QEMU stopped: ' + (self.folder / 'qemu.log').read_text())

    def type(self, text):
        for keys in strokes(text):
            self.command('send-key', keys=[{'type': 'qcode', 'data': key} for key in keys], **{'hold-time': 20})
            time.sleep(0.05)

    def click(self, text, column):
        """Click on the screen, `column` characters into the first place with this text."""
        for row, line in enumerate(self.screen().splitlines()):
            if text in line:
                break
        else:
            raise AssertionError('not on the screen')
        # To the corner first; then 8 steps of the mouse are a column, and 16 a row.
        moves = [(-120, -120)] * 8
        x, y = (line.index(text) - 2 + column) * 8 + 4, row * 16 + 8
        while x or y:
            moves.append((min(x, 100), min(y, 100)))
            x, y = x - moves[-1][0], y - moves[-1][1]
        for x, y in moves:
            self.command('input-send-event', events=[{'type': 'rel', 'data': {'axis': 'x', 'value': x}},
                                                     {'type': 'rel', 'data': {'axis': 'y', 'value': y}}])
            time.sleep(0.05)
        for down in True, False:
            self.command('input-send-event', events=[{'type': 'btn', 'data': {'down': down, 'button': 'left'}}])
            time.sleep(0.15)

    def memory(self, address, size):
        self.command('pmemsave', val=address, size=size, filename='memory.bin')
        return (self.folder / 'memory.bin').read_bytes()

    def screen(self):
        size = (self.memory(0x484, 1)[0] + 1) * 160    # the BIOS keeps the last line there
        data = self.memory(0xb8000, size)
        return ''.join('| %s\n' % data[row:row + 160:2].decode('cp437').rstrip() for row in range(0, size, 160))

    def expect(self, text, seconds):
        end = time.monotonic() + seconds
        while text not in self.screen():
            if time.monotonic() > end:
                raise AssertionError('no answer in %d s' % seconds)
            time.sleep(0.1)

    def close(self):
        self.process.kill()
        self.process.wait()
        self.log.close()


class Case:
    def __init__(self, name, files=(), folders=()):
        self.name = name
        self.base = Path(tempfile.mkdtemp(prefix='vc-%s-' % name, dir=scratch()))
        self.disk = '%s@@%d' % (self.base / 'disk.img', PARTITION)
        self.work = self.base / 'c/WORK'
        self.work.mkdir(parents=True)
        self.vc = self.base / 'c/VC'
        self.vc.mkdir()
        for program in ('VC.COM', 'VC.OVL', 'VC.HLP'):
            if (BUILD / program).exists():
                shutil.copy(BUILD / program, self.vc)
        for folder in folders:
            (self.work / folder).mkdir(parents=True)
        for file, data in dict(files).items():
            (self.work / file).write_bytes(data)
        self.output = ''
        self.floppy = None

    def make_disks(self, long_names):
        boot, disk = self.base / 'boot.img', self.base / 'disk.img'
        shutil.copyfile(IMAGE, boot)
        for name, text in ('CONFIG.SYS', CONFIG), ('AUTOEXEC.BAT', AUTOEXEC % ('LFN.EXE\r\n' if long_names else '')):
            mtools('mcopy', '-o', '-i', boot, '-', '::' + name, input=text.encode())
        sectors = CYLINDERS * HEADS * SECTORS
        with open(disk, 'wb') as image:
            image.truncate(sectors * 512)
            image.seek(446)
            image.write(bytes([0x80, 1, 1, 0, 4, HEADS - 1, SECTORS, CYLINDERS - 1]))
            image.write(SECTORS.to_bytes(4, 'little') + (sectors - SECTORS).to_bytes(4, 'little'))
            image.seek(510)
            image.write(b'\x55\xaa')
        mtools('mformat', '-i', self.disk, '-t', CYLINDERS, '-h', HEADS, '-n', SECTORS, '-H', SECTORS, '-c', 4, '::')
        with open(disk, 'r+b') as image:
            image.seek(PARTITION + 3)
            image.write(b'MSDOS4.0')    # DOS trusts the parameters of the disk only with its own name
        mtools('mcopy', '-i', self.disk, '-', '::DONE.BAT', input=DONE.encode())
        for folder in self.vc, self.work:
            mtools('mmd', '-i', self.disk, '::' + folder.name)
            # VC shows the files in the order of the directory.
            for path in sorted(folder.iterdir()):
                mtools('mcopy', '-s', '-m', '-i', self.disk, path, '::' + folder.name)
                if not path.stat().st_mode & 0o200:    # os.access() says yes to root
                    mtools('mattrib', '-i', self.disk, '+r', '::%s/%s' % (folder.name, path.name))

    def run(self, *steps, start=True, finish=True, directory='c:\\work', before='', switches='', long_names=True, error3=False, seconds=20):
        """Steps are (kind, text): type, expect, screen, click, eject, wait. With start, VC is
        started and its panels are on the screen; with finish, it must quit to
        a prompt that works, which shows that memory is in order. `before` is
        typed before VC is started with `switches`. With error3, missing files
        are reported as DOSLFN does it; see error3.asm."""
        script = [('expect', 'DOS is ready')]
        if long_names:    # many tests would pass with short names too
            script += [('expect', 'Installing FAT long filename services')]
        if error3:
            source = Path(__file__).with_name('error3.asm')
            subprocess.run(['nasm', '-f', 'bin', '-o', str(self.vc / 'ERROR3.COM'), str(source)], check=True)
            script += [('type', 'c:\\vc\\error3{ENTER}'), ('expect', 'Missing files are now error 3')]
        if start:
            script += [('type', 'cls{ENTER}%scd %s{ENTER}c:\\vc\\vc%s{ENTER}' % (before, directory, switches)), ('expect', '10Quit')]
        script += steps
        if finish:
            if start:    # the keys of the panels come back when VC is done
                script += [('expect', '2Menu')]
            script += [('type', '{F10}'), ('wait', '700'), ('type', '{ENTER}'), ('wait', '700'),
                       ('type', 'c:\\done{ENTER}'), ('expect', 'All is well')]
        self.make_disks(long_names)
        machine = Machine(self.base, ['boot.img'] + (['b.img'] if self.floppy else []))
        try:
            for kind, text in script:
                try:
                    self.step(machine, kind, text, seconds)
                except AssertionError as error:
                    if machine.process.poll() is None:
                        self.output += 'SCREEN at the failure\n' + machine.screen()
                    raise AssertionError('%s %r: %s' % (kind, text, error)) from error
        finally:
            machine.close()
        shutil.rmtree(self.base / 'c')
        (self.base / 'c').mkdir()
        mtools('mcopy', '-s', '-n', '-i', self.disk, '::*', self.base / 'c')
        if finish:
            self.check_memory()
        return self.output

    def step(self, machine, kind, text, seconds):
        if kind == 'type':
            machine.type(text)
        elif kind == 'expect':
            machine.expect(text, seconds)
        elif kind == 'screen':
            self.output += 'SCREEN %s\n%s' % (text, machine.screen())
        elif kind == 'click':
            machine.click(*text)
        elif kind == 'eject':
            machine.command('eject', device=text, force=True)
        elif kind == 'wait':
            time.sleep(int(text) / 1000)
        else:
            raise ValueError('unknown step ' + kind)

    def check_memory(self):
        """MEM could walk the memory blocks, and none of them belongs to VC."""
        report = (self.base / 'c/MEM.TXT').read_text(encoding='cp437')
        assert 'largest executable program size' in report.lower(), 'mem /c failed: ' + report.strip()
        assert not re.search(r'^\s*VC\s', report, re.MULTILINE), 'VC is still in memory'

    def make_floppy(self):
        """An empty disk of 360K as B:."""
        self.floppy = self.base / 'b.img'
        mtools('mformat', '-C', '-f', '360', '-i', self.floppy, '::')

    def floppy_files(self):
        return mtools('mdir', '-b', '-i', self.floppy, '::').decode().split()

    def dates(self, folder):
        """{name: (date, time)} of a folder on the disk."""
        listing = mtools('mdir', '-i', self.disk, '::WORK/' + folder).decode('cp437')
        return {name: (date, clock) for date, clock, name in
                re.findall(r'(\d{4}-\d\d-\d\d) +(\d+:\d\d) +(\S.*?) *$', listing, re.MULTILINE)}

    def names(self, folder='.'):
        return sorted(path.name for path in (self.work / folder).iterdir())

    def read(self, file):
        return (self.work / file).read_bytes()

    def remove(self):
        shutil.rmtree(self.base, ignore_errors=True)


def scratch():
    folder = ROOT / 'build/lfn'
    folder.mkdir(parents=True, exist_ok=True)
    return folder
