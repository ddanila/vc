#!/usr/bin/env python3
"""Make the ZIP file of a release.

    tools/package.py <built programs> <output.zip>

It has the programs, the files in package/ and the license, all in one
directory. The texts are LF here and CRLF in the ZIP. The same input gives the
same ZIP: the time of all files is that of the release.
"""
from pathlib import Path
import re
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
RELEASED = (2026, 12, 29, 4, 10, 0)
PROGRAMS = 'VC.COM', 'VC.OVL', 'VC.HLP'
BINARY = 'VC.INI',
TEXTS = ('VC.EXT', 'VCVIEW.EXT', 'VCEDIT.EXT', 'VC.MNU', 'ARCHIVES.MNU', 'FORMAT.MNU', 'VCINFO.TXT', 'VCNEWS.TXT')


def text(path):
    data = path.read_bytes().replace(b'\r\n', b'\n')
    if not data.isascii() or b'\r' in data or not data.endswith(b'\n'):
        sys.exit('%s: must be ASCII, in whole lines' % path)
    if any(len(line.expandtabs()) > 78 for line in data.split(b'\n')):
        sys.exit('%s: a line is too long for the screen' % path)
    return data.replace(b'\n', b'\r\n')


programs, output = Path(sys.argv[1]), Path(sys.argv[2])
package = ROOT / 'package'
others = {path.name for path in package.iterdir()} ^ set(BINARY + TEXTS)
if others:
    sys.exit('package/ and the list in tools/package.py differ: ' + ', '.join(sorted(others)))

files = [(name, (programs / name).read_bytes()) for name in PROGRAMS]
files += [(name, (package / name).read_bytes()) for name in BINARY]
files += [(name, text(package / name)) for name in TEXTS]
files += [('LICENSE.TXT', text(ROOT / 'versions/4.99/LICENSE.TXT'))]

version = re.search(rb"^VcVersion\s+EQU\s+'(.*)'", (ROOT / 'versions/4.99/VCDATA.INC').read_bytes(), re.M)[1]
for name in 'VCINFO.TXT', 'VCNEWS.TXT':
    if b'Version ' + version not in dict(files)[name]:
        sys.exit('%s: not about version %s' % (name, version.decode()))

part = output.with_suffix('.tmp')
with zipfile.ZipFile(part, 'w') as archive:
    for name, data in files:
        info = zipfile.ZipInfo(name, RELEASED)
        info.create_system = 0                  # DOS
        info.external_attr = 0x20               # archive
        info.compress_type = zipfile.ZIP_DEFLATED
        archive.writestr(info, data, compresslevel=9)
part.replace(output)
print('%s: %d files, %d bytes' % (output, len(files), output.stat().st_size))
