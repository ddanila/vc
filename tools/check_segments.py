#!/usr/bin/env python3
"""Print the segment sizes of VC.OVL from the JWasm listing and fail when a
segment outgrows its 64K. JWasm itself does not check the data group.

    tools/check_segments.py build/4.99.10/VCOVL.LST
"""
import re
import sys

LIMIT = 0x10000
GROUP = ('Subs', '_DATA', 'CONST', 'STACK')     # Dgroup, plus the stack above it

sizes = {}
with open(sys.argv[1], encoding='latin-1') as listing:
    for line in listing:
        m = re.match(r'(\w+)[ .]+16 Bit\s+([0-9A-F]+)\s+(?:Word|Para)', line)
        if m:
            sizes[m[1]] = int(m[2], 16)
missing = [n for n in GROUP + ('VCOVL_TEXT', 'Subs2') if n not in sizes]
if missing:
    sys.exit('no segment %s in %s' % (', '.join(missing), sys.argv[1]))

# Each part may start at the next paragraph.
group = sum((sizes[n] + 15) & ~15 for n in GROUP)
status = 0
for name, size in (('code', sizes['VCOVL_TEXT']), ('Subs2', sizes['Subs2']), ('data group', group)):
    print('%-10s %5d bytes, %5d free' % (name, size, LIMIT - size))
    if size > LIMIT:
        print('%s is over 64K' % name, file=sys.stderr)
        status = 1
print('           ' + ', '.join('%s %d' % (n, sizes[n]) for n in GROUP))
sys.exit(status)
