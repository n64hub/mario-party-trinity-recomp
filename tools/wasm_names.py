#!/usr/bin/env python3
# WebAssembly objects' names, for the page's build (tools/build_web.sh): llvm-objcopy renames no symbol of one, so this
# reads them for tools/coff_names.py, which makes the maps, and writes an object with a map's names in it.
#
#   wasm_names.py <map> <object> <renamed object>     repeated, any number of the three
#
# <map> is a file as llvm-objcopy --redefine-syms takes: "<name> <new name>" a line. An object's names are in its
# "linking" section (tool-conventions' Linking.md): the symbol table, where an undefined function, global, table or tag
# has its import's name unless it says one of its own, and the COMDAT groups, a weak function's under its own name.
# Everything else is copied as it is: code and relocations call a symbol by its place in that table, which stays.
import sys

MAGIC = b"\0asm\x01\0\0\0"
CUSTOM, IMPORT = 0, 2
COMDAT_INFO, SYMBOL_TABLE = 7, 8
FUNCTION, DATA, GLOBAL, SECTION, TAG, TABLE = range(6)
WEAK, LOCAL, UNDEFINED, EXPLICIT_NAME = 0x1, 0x2, 0x10, 0x40


class Reader:
    def __init__(self, data, at=0):
        self.data, self.at = data, at

    def leb(self):
        value = shift = 0
        while True:
            byte = self.data[self.at]
            self.at += 1
            value |= (byte & 0x7F) << shift
            shift += 7
            if not byte & 0x80:
                return value

    def bytes(self, size):
        self.at += size
        return self.data[self.at - size:self.at]

    def string(self):
        return self.bytes(self.leb())


def leb(value):
    out = bytearray()
    while True:
        byte = value & 0x7F
        value >>= 7
        out.append(byte | (0x80 if value else 0))
        if not value:
            return bytes(out)


def string(s):
    return leb(len(s)) + s


def sections(data, path):
    """(id, payload) of each section."""
    if data[:8] != MAGIC:
        sys.exit(f"wasm_names.py: {path} is not a WebAssembly object")
    r = Reader(data, 8)
    while r.at < len(data):
        kind = r.data[r.at]
        r.at += 1
        yield kind, r.bytes(r.leb())


def limits(r):
    flags = r.leb()
    r.leb()
    if flags & 1:
        r.leb()


def imports(payload):
    """(module, field, kind, the rest's bytes) of each import."""
    r = Reader(payload)
    for _ in range(r.leb()):
        module, field, kind = r.string(), r.string(), r.bytes(1)[0]
        start = r.at
        if kind == 0:  # a function: its type
            r.leb()
        elif kind == 1:  # a table: its elements' type and its size
            r.leb()
            limits(r)
        elif kind == 2:  # a memory
            limits(r)
        elif kind == 3:  # a global: its type and whether it changes
            r.bytes(2)
        elif kind == 4:  # a tag
            r.bytes(1)
            r.leb()
        else:
            sys.exit(f"wasm_names.py: an import of kind {kind}")
        yield module, field, kind, payload[start:r.at]


def linking(payload):
    """The "linking" section's version and its parts, (kind, payload) each."""
    r = Reader(payload)
    r.string()
    version = r.leb()
    parts = []
    while r.at < len(payload):
        kind = r.leb()
        parts.append((kind, r.bytes(r.leb())))
    return version, parts


def table(payload, imported):
    """(kind, flags, name, the rest's bytes) of each symbol: the name None for a section's, and the import's for one that
    has none of its own. The rest is what stands beside the name, before it for all but data's."""
    r = Reader(payload)
    for _ in range(r.leb()):
        kind, flags = r.bytes(1)[0], r.leb()
        name = None
        start = r.at
        if kind == DATA:
            name = r.string()
            start = r.at
            if not flags & UNDEFINED:
                r.leb(), r.leb(), r.leb()
            rest = payload[start:r.at]
        else:
            index = r.leb()
            rest = payload[start:r.at]
            if kind != SECTION:
                if not flags & UNDEFINED or flags & EXPLICIT_NAME:
                    name = r.string()
                else:
                    name = imported[kind][index]
        yield kind, flags, name, rest


# An import's kind, as the symbol table counts them.
IMPORTED_AS = {0: FUNCTION, 1: TABLE, 3: GLOBAL, 4: TAG}


def imported_names(data, path):
    names = {FUNCTION: [], TABLE: [], GLOBAL: [], TAG: []}
    for kind, payload in sections(data, path):
        if kind == IMPORT:
            for _, field, what, _ in imports(payload):
                if what in IMPORTED_AS:
                    names[IMPORTED_AS[what]].append(field)
    return names


def is_linking(payload):
    return payload.startswith(string(b"linking"))


def symbols(path):
    """(name, defined, merged) of each symbol of an object that others may see: merged, a weak one."""
    data = open(path, "rb").read()
    names = imported_names(data, path)
    for kind, payload in sections(data, path):
        if kind != CUSTOM or not is_linking(payload):
            continue
        for part, content in linking(payload)[1]:
            if part == SYMBOL_TABLE:
                for what, flags, name, _ in table(content, names):
                    # A tag (a C++ exception's, longjmp's) is one for the whole program.
                    if name is not None and what != TAG and not flags & LOCAL:
                        yield name.decode(), not flags & UNDEFINED, bool(flags & WEAK)


def rename(data, renames, path):
    """The object with each name in renames ({bytes: bytes}) replaced."""
    names = imported_names(data, path)
    out = bytearray(MAGIC)
    for kind, payload in sections(data, path):
        if kind == IMPORT:
            entries = list(imports(payload))
            payload = leb(len(entries)) + b"".join(
                string(module) + string(renames.get(field, field) if what in IMPORTED_AS and what != 4 else field) +
                bytes([what]) + rest
                for module, field, what, rest in entries)
        elif kind == CUSTOM and is_linking(payload):
            version, parts = linking(payload)
            payload = string(b"linking") + leb(version)
            for part, content in parts:
                if part == SYMBOL_TABLE:
                    content = renamed_table(content, names, renames)
                elif part == COMDAT_INFO:
                    content = renamed_comdats(content, renames)
                payload += leb(part) + string(content)
        out += bytes([kind]) + string(payload)
    return bytes(out)


def renamed_table(content, names, renames):
    entries = list(table(content, names))
    out = [leb(len(entries))]
    for kind, flags, name, rest in entries:
        if name is not None and kind != TAG and not flags & LOCAL:
            name = renames.get(name, name)
        out.append(bytes([kind]) + leb(flags))
        if kind == DATA:
            out.append(string(name) + rest)
        else:
            out.append(rest)
            if kind != SECTION and (not flags & UNDEFINED or flags & EXPLICIT_NAME):
                out.append(string(name))
    return b"".join(out)


def renamed_comdats(content, renames):
    r = Reader(content)
    count = r.leb()
    out = [leb(count)]
    for _ in range(count):
        name = r.string()
        start = r.at
        r.leb()  # flags
        for _ in range(r.leb()):
            r.leb(), r.leb()  # what each member is, and which
        out.append(string(renames.get(name, name)) + content[start:r.at])
    return b"".join(out)


def main():
    if len(sys.argv) < 4 or len(sys.argv) % 3 != 1:
        sys.exit("wasm_names.py <map> <object> <renamed object> ...")
    maps = {}
    for at in range(1, len(sys.argv), 3):
        names, source, dest = sys.argv[at:at + 3]
        if names not in maps:
            with open(names, "rb") as f:
                maps[names] = dict(line.split() for line in f)
        with open(source, "rb") as f:
            data = f.read()
        with open(dest, "wb") as f:
            f.write(rename(data, maps[names], source))


if __name__ == "__main__":
    main()
