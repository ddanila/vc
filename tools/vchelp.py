#!/usr/bin/env python3
"""Convert the help file of Volkov Commander to text and back.

    vchelp.py make help.txt "VC 4.99.10 Help" VC.HLP
    vchelp.py text VC.HLP help.txt

VC.HLP is a Norton Guide of one index and one level of topics. Everything
behind the header is XORed with 1Ah. In the text a topic is

    === its line in the index
    its lines, 62 characters at most (one more blank does not matter)

^b and ^u switch bold and underlined on and off, ^^ is a circumflex. {n}
stands for the bytes FF n, which are n blanks; the index needs {6} for a
subordinate topic. VC finds a topic by its number, so the first 58 must be in
the order of the *_H constants in VCDATA.INC.
"""
import re
import struct
import sys

HEADER = 26                 # bytes before the lines of an entry
ROOT = 0x1c2                # the index
LIMIT = 3000 - 0x20 - 1     # LenHelp in VCDATA.INC
NONE = 0xffff
COPYRIGHT = 'Copyright (C) 1991-2000 by Vsevolod V. Volkov'


# Characters below 32 are arrows and the like on the screen
GLYPHS = str.maketrans({0x07: '\u2022', **{0x10 + i: glyph for i, glyph in enumerate('\u25ba\u25c4\u2195\u203c\u00b6\u00a7\u25ac\u21a8\u2191\u2193\u2192\u2190\u221f\u2194\u25b2\u25bc')}})
CODES = {ord(glyph): chr(byte) for byte, glyph in GLYPHS.items()}


def code(data):
    return bytes(byte ^ 0x1a for byte in data)


def line_out(raw):
    return re.sub(rb'\xff(.)', lambda m: b'{%d}' % m[1][0], raw, flags=re.S).decode('cp437').translate(GLYPHS)


def line_in(text):
    return re.sub(rb'\{(\d+)\}', lambda m: bytes((0xff, int(m[1]))), text.translate(CODES).encode('cp437'))


def read(data):
    plain = code(data)

    def entry(at):
        head = struct.unpack_from('<13H', plain, at)
        return head, plain[at + HEADER:at + HEADER + head[1]]
    head, body = entry(struct.unpack_from('<I', plain, 0x194)[0])
    count = head[2]
    names = body[count * 6:].split(b'\0')[:count]
    topics = []
    for i, name in enumerate(names):
        head, text = entry(struct.unpack_from('<HI', body, i * 6)[1])
        lines = text.split(b'\0')
        assert lines.pop() == b'' and len(lines) == head[2]
        topics.append((line_out(name), [line_out(line) for line in lines]))
    title, copyright = (data[at:at + size].split(b'\0')[0].decode('cp437') for at, size in ((8, 40), (0x30, 66)))
    return title, copyright, topics


def write(title, copyright, topics):
    names = b''.join(line_in(name) + b'\0' for name, _ in topics)
    index_size = len(topics) * 6 + len(names)
    if index_size > LIMIT:
        raise SystemExit('the index is too long')
    at = ROOT + HEADER + index_size
    table, bodies, string = b'', b'', len(topics) * 6
    for i, (name, lines) in enumerate(topics):
        body = b''.join(line_in(line) + b'\0' for line in lines)
        if len(body) > LIMIT:
            raise SystemExit('topic too long by %d bytes: %s' % (len(body) - LIMIT, name))
        for line in lines:
            bare = re.sub(r'\^[bunrBUNR]', '', line).replace('^^', '^')
            width = len(re.sub(r'\{(\d+)\}', lambda m: ' ' * int(m[1]), bare))
            if width > 63:
                raise SystemExit('line of %d characters in%s: %s' % (width, name, line))
        table += struct.pack('<HI', string, at)
        string += len(line_in(name)) + 1
        entry = struct.pack('<13H', 1, len(body), len(lines), 0, i, ROOT, 0, 0, 0, NONE, NONE, NONE, NONE) + body
        bodies += entry
        at += len(entry)
    index = struct.pack('<13H', 0, index_size, len(topics), 0, NONE, NONE, NONE, 0, 0, 0, 0, 0, 0) + table + names
    header = bytearray(0x17a)
    header[:8] = b'NG\0\1\0\0\1\0'
    header[8:8 + len(title)] = title.encode('cp437')
    header[0x30:0x30 + len(copyright)] = copyright.encode('cp437')
    # The menu of the guide: VC uses only the offset of the index in it
    menu = struct.pack('<13H5I', 2, 0x2e, 2, 4, *[0] * 9, ROOT, 0x25, 0, 0x2d, 0) + b'Volkov Commander\0VC Main\0'
    header += code(menu.ljust(ROOT - 0x17a, b'\0'))
    return bytes(header) + code(index + bodies)


def main():
    if len(sys.argv) == 4 and sys.argv[1] == 'text':
        with open(sys.argv[2], 'rb') as file:
            topics = read(file.read())[2]
        with open(sys.argv[3], 'w', encoding='utf-8') as out:
            for name, lines in topics:
                out.write('=== %s\n' % name + ''.join(line + '\n' for line in lines))
    elif len(sys.argv) == 5 and sys.argv[1] == 'make':
        topics = []
        with open(sys.argv[2], encoding='utf-8') as file:
            for line in file.read().split('\n')[:-1]:
                if line.startswith('=== '):
                    topics.append((line[4:], []))
                else:
                    topics[-1][1].append(line)
        guide = write(sys.argv[3], COPYRIGHT, topics)    # Before the file is made: this finds the errors
        with open(sys.argv[4], 'wb') as out:
            out.write(guide)
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
