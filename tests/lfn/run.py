#!/usr/bin/env python3
"""Run the tests under MS-DOS 7.1 (see machine.py), several machines at once.

    tests/lfn/run.py [-j N] [part of a name]...
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import importlib
from pathlib import Path
import sys
import time

sys.path.insert(0, str(Path(__file__).parent))
import machine    # noqa: E402

parser = argparse.ArgumentParser()
parser.add_argument('-j', type=int, default=6)
parser.add_argument('names', nargs='*')
options = parser.parse_args()
if machine.missing():
    print('SKIP: tests under MS-DOS 7.1 need ' + ', '.join(machine.missing()))
    sys.exit(0)

tests = []
for file in sorted(Path(__file__).parent.glob('test_*.py')):
    for test, files, folders in importlib.import_module(file.stem).TESTS:
        name = '%s.%s' % (file.stem[5:], test.__name__)
        if not options.names or any(part in name for part in options.names):
            tests.append((name, test, files, folders))


def run(entry):
    name, test, files, folders = entry
    case, start, failure = machine.Case(name, files, folders), time.time(), None
    try:
        test(case)
    except Exception as error:    # a failure of one test must not stop the others
        failure = '%s: %s' % (type(error).__name__, error)
    if not failure:
        case.remove()
    print('%s %-28s %4.1f s' % ('FAIL' if failure else 'PASS', name, time.time() - start), flush=True)
    return failure and (name, failure, case)


with ThreadPoolExecutor(options.j) as pool:
    failures = [failure for failure in pool.map(run, tests) if failure]
for name, failure, case in failures:
    print('\n=== %s: %s\n%s\nfiles kept in %s' % (
        name, failure, '\n'.join(line for line in case.output.split('\n') if line.startswith(('MSDOS', '|'))), case.base))
print('%d passed, %d failed' % (len(tests) - len(failures), len(failures)))
sys.exit(bool(failures))
