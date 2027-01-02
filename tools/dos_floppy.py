#!/usr/bin/env python3
"""Get a floppy of the ddanila/msdos release that the builds and tests boot.

    tools/dos_floppy.py minimal|extras

Prints the path of the image in build/.cache. It is downloaded when it is not
there or is damaged, and gets its name only when its checksum is right.
"""
import hashlib
import os
from pathlib import Path
import shutil
import sys
import time
import urllib.request

CACHE = Path(__file__).resolve().parents[1] / 'build/.cache'
RELEASE = 'https://github.com/ddanila/msdos/releases/download/0.3/'
FLOPPIES = {
    'minimal': ('floppy-minimal.img', '369d0bc68f7240f1cce751817ba599c23dcb4aa15a89db087f73489da07b5bdd'),
    'extras': ('floppy-extras.img', '2f1b5d714d47e219f884c053267012cb8ba3387bae1e7cc514d084fd95b582a2'),
}
ATTEMPTS = 4


def good(path, sha256):
    return path.exists() and hashlib.sha256(path.read_bytes()).hexdigest() == sha256


def floppy(kind):
    name, sha256 = FLOPPIES[kind]
    image = CACHE / name
    if good(image, sha256):
        return image
    CACHE.mkdir(parents=True, exist_ok=True)
    partial = CACHE / ('%s.%d.tmp' % (name, os.getpid()))
    try:
        for attempt in range(1, ATTEMPTS + 1):
            print('downloading %s%s' % (RELEASE, name), file=sys.stderr)
            try:
                with urllib.request.urlopen(RELEASE + name, timeout=60) as source, open(partial, 'wb') as target:
                    shutil.copyfileobj(source, target)
                if good(partial, sha256):
                    partial.replace(image)
                    return image
                problem = 'wrong checksum'
            except OSError as error:
                problem = error
            print('%s: %s' % (name, problem), file=sys.stderr)
            if attempt < ATTEMPTS:
                time.sleep(2 ** attempt)
    finally:
        if partial.exists():
            partial.unlink()
    raise SystemExit('cannot download %s%s' % (RELEASE, name))


if __name__ == '__main__':
    if len(sys.argv) != 2 or sys.argv[1] not in FLOPPIES:
        raise SystemExit(__doc__)
    print(floppy(sys.argv[1]))
