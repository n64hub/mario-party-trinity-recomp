"""The data file system of Mario Party 1, 2 and 3 (US), the one each game's DataRead reads by dir << 16 | file.

  py -3 -I tools/mainfs.py GAME ROM list                 dirs, file counts, compression types
  py -3 -I tools/mainfs.py GAME ROM ls DIR               files of a dir (size, compression, magic)
  py -3 -I tools/mainfs.py GAME ROM get DIR FILE OUT     one file, decoded, to OUT
  py -3 -I tools/mainfs.py GAME ROM check                decode every file, report failures

GAME is mp1, mp2 or mp3. The three games share the layout (big endian), at the ROM address each main's DataInit is
given:
  fs:   u32 ndirs,  u32 dir_off[ndirs]   (from the fs's start)
  dir:  u32 nfiles, u32 file_off[nfiles] (from the dir's start)
  file: u32 decoded_size, u32 comp_type, data at +8
Compression (DecodeData): 0 none, 1 LZSS (1 KiB window from 0x3BE), 2/3/4 "slide" (32-bit flag words, 12-bit
distance), 5 RLE. MP1 has only 0 and 1.
"""
import struct, sys

BASES = {'mp1': 0x31C7E0, 'mp2': 0x41DD30, 'mp3': 0x557E20}


def u32(b, o):
    return struct.unpack_from('>I', b, o)[0]


def lz(src, size):
    out = bytearray(); win = bytearray(1024); wp = 0x3BE; i = 0
    while len(out) < size:
        flags = src[i]; i += 1
        for bit in range(8):
            if len(out) >= size:
                break
            if flags & (1 << bit):
                c = src[i]; i += 1
                out.append(c); win[wp] = c; wp = (wp + 1) & 0x3FF
            else:
                b1, b2 = src[i], src[i + 1]; i += 2
                off = b1 | ((b2 & 0xC0) << 2); n = (b2 & 0x3F) + 3
                for k in range(n):
                    c = win[(off + k) & 0x3FF]
                    out.append(c); win[wp] = c; wp = (wp + 1) & 0x3FF
    return bytes(out[:size])


def slide(src, size, skip=4):
    out = bytearray(); i = skip; code = 0; bits = 0
    while len(out) < size:
        if bits == 0:
            code = u32(src, i); i += 4; bits = 32
        if code & 0x80000000:
            out.append(src[i]); i += 1
        else:
            v = (src[i] << 8) | src[i + 1]; i += 2
            n = v >> 12; back = (v & 0xFFF) + 1
            if n == 0:
                n = src[i] + 18; i += 1
            else:
                n += 2
            p = len(out) - back
            for k in range(n):
                out.append(out[p + k] if p + k >= 0 else 0)
        code = (code << 1) & 0xFFFFFFFF; bits -= 1
    return bytes(out[:size])


def rle(src, size):
    out = bytearray(); i = 0
    while len(out) < size:
        c = src[i]; i += 1
        if c & 0x80:
            n = c & 0x7F; out += src[i:i + n]; i += n
        else:
            out += bytes([src[i]]) * c; i += 1
    return bytes(out[:size])


class FS:
    def __init__(self, rom, base):
        self.rom = rom; self.base = base
        n = u32(rom, base)
        self.dirs = [base + u32(rom, base + 4 + 4 * i) for i in range(n)]

    def files(self, d):
        db = self.dirs[d]; n = u32(self.rom, db)
        return [db + u32(self.rom, db + 4 + 4 * i) for i in range(n)]

    def info(self, d, f):
        fo = self.files(d)[f]
        return fo, u32(self.rom, fo), u32(self.rom, fo + 4)

    def get(self, d, f):
        fo, size, ct = self.info(d, f)
        src = self.rom[fo + 8: fo + 8 + size * 2 + 0x100]
        if ct == 0:
            return src[:size]
        if ct == 1:
            return lz(src, size)
        if ct in (2, 3, 4):
            return slide(src, size)
        if ct == 5:
            return rle(src, size)
        raise ValueError('comp type %d' % ct)


def magic(b):
    m = b[:4]
    return m.decode('latin1') if all(32 <= c < 127 for c in m) else m.hex()


def main():
    game = sys.argv.pop(1)
    rom = open(sys.argv[1], 'rb').read()
    fs = FS(rom, BASES[game]); cmd = sys.argv[2] if len(sys.argv) > 2 else 'list'
    if cmd == 'list':
        print('mainfs at ROM 0x%X, %d dirs' % (fs.base, len(fs.dirs)))
        for d in range(len(fs.dirs)):
            fl = fs.files(d); cts = {}
            for fo in fl:
                ct = u32(rom, fo + 4); cts[ct] = cts.get(ct, 0) + 1
            print('dir %3d (0x%02X) rom 0x%X files %4d comp %s' % (d, d, fs.dirs[d], len(fl), cts))
    elif cmd == 'ls':
        d = int(sys.argv[3], 0)
        for f in range(len(fs.files(d))):
            fo, size, ct = fs.info(d, f)
            data = fs.get(d, f)
            print('%d/%d (0x%08X) rom 0x%X size 0x%X comp %d %s' % (d, f, (d << 16) | f, fo, size, ct, magic(data)))
    elif cmd == 'get':
        d, f = int(sys.argv[3], 0), int(sys.argv[4], 0)
        open(sys.argv[5], 'wb').write(fs.get(d, f))
    elif cmd == 'check':
        bad = 0
        for d in range(len(fs.dirs)):
            for f in range(len(fs.files(d))):
                try:
                    fs.get(d, f)
                except Exception as e:
                    bad += 1; print('fail %d/%d: %r' % (d, f, e))
        print('failures:', bad)


if __name__ == '__main__':
    main()
