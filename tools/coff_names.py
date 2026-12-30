#!/usr/bin/env python3
# The Windows build's way of keeping a guest game's names (MP2's, MP1's) from meeting MP3's and each other's
# (tools/build_windows.sh), where the Linux build links each guest into one object and makes its names local
# (tools/build.sh): COFF has no partial link, so every name the guest's objects define is renamed instead,
# <prefix>_<name> (mp2_, mp1_), in its definition and in every object of that guest that uses it. Each object then
# keeps calling its own game's code, and what the guest calls outside itself (the runtime, RT64, RecompFrontend, the
# C runtime) is still MP3's. The names kept are the ones the Linux build keeps global: C++ inline functions and
# templates and the static data some hold, and the compiler's constants (each in a COMDAT of copies the linker picks
# one of), so they merge with MP3's, one copy and one state.
#
# The page's build (tools/build_web.sh) does the same with WebAssembly objects, which have no partial link that makes
# names local either: tools/wasm_names.py reads and renames those, and the names kept there are the weak C++ ones.
#
#   coff_names.py <prefix> <map dir> <object>...
#
# Writes the maps, llvm-objcopy --redefine-syms', and <map dir>/maps.txt, the map of each object, in the order given:
# <map dir>/names.txt, but for an object that defines a name the rest call by another, mp_survey_goto (the game's
# src/game/survey.cpp) or one of the guest's switches tools/guest_settings.txt names. Each of those has a map of its
# own, <map dir>/own_<n>.txt: it may define one switch and call another (MP1's src/game/config.cpp defines its
# recomp_zoom_2d_backgrounds and calls mp_background_colors_on), which goes to MP3's as anyone's call. Seven names
# get the names src/ calls them by, as on Linux: register_overlays, register_patches, recomp_entrypoint,
# get_entrypoint_address and aspMain_run (src/combined.cpp's), init_netplay and set_play_aspect_source
# (src/online.cpp's), each found as one defined function (a C name or a C++ one, MSVC's ?name@... or the page's
# _Z4namev).
# The game's hook mp_survey_goto is <prefix>_survey_goto where survey.cpp defines it, and <prefix>_goto_hook where the
# recompiled code calls it (combined.cpp's). A switch of tools/guest_settings.txt is <prefix>_<name> where the guest
# defines it, left unused, and MP3's switch where the guest calls it, as on Linux.
import os
import re
import struct
import sys

import wasm_names

COMDAT = 0x1000
STATIC, EXTERNAL, WEAK_EXTERNAL = 3, 2, 105
BIGOBJ_CLASS = bytes.fromhex("c7a1bad1eebaa94baf20faf66aa4dcb8")


def symbols(path):
    """(name, defined, merged) of each external symbol of a COFF object, regular or /bigobj: merged, a COMDAT
    the linker keeps one of (an inline function, a template, the static data they hold). Of a WebAssembly object, a
    weak one."""
    data = open(path, "rb").read()
    if data.startswith(wasm_names.MAGIC):
        yield from wasm_names.symbols(path)
        return
    sig1, sig2 = struct.unpack_from("<HH", data, 0)
    if sig1 == 0 and sig2 == 0xFFFF and data[12:28] == BIGOBJ_CLASS:
        nsect, symptr, nsym = struct.unpack_from("<III", data, 44)
        sect_at, rec, secfmt = 56, 20, "<i"
    else:
        nsect, _, symptr, nsym, opt = struct.unpack_from("<HIIIH", data, 2)
        sect_at, rec, secfmt = 20 + opt, 18, "<h"
    flags = [struct.unpack_from("<I", data, sect_at + 40 * i + 36)[0] for i in range(nsect)]
    strtab = symptr + rec * nsym
    # A COMDAT section's selection, from its section symbol's aux record: NODUPLICATES (1) is one strong definition
    # (clang-cl gives every function a COMDAT of its own), the others one of many copies the linker picks from.
    merged = set()
    for i in range(nsym):
        at = symptr + rec * i
        section = struct.unpack_from(secfmt, data, at + 12)[0]
        if data[at + rec - 2] == STATIC and data[at + rec - 1] and 0 < section <= nsect and section not in merged:
            if flags[section - 1] & COMDAT and data[at + rec + 14] not in (0, 1, 5):
                merged.add(section)
    i = 0
    while i < nsym:
        at = symptr + rec * i
        raw = data[at:at + 8]
        if raw[:4] == b"\0\0\0\0":
            off = strtab + struct.unpack_from("<I", raw, 4)[0]
            name = data[off:data.index(b"\0", off)]
        else:
            name = raw.rstrip(b"\0")
        section = struct.unpack_from(secfmt, data, at + 12)[0]
        cls, naux = data[at + rec - 2], data[at + rec - 1]
        if cls == EXTERNAL or cls == WEAK_EXTERNAL:
            defined = cls == WEAK_EXTERNAL or section > 0
            comdat = section in merged
            yield name.decode("latin-1"), defined, comdat
        i += 1 + naux


def kept(name, comdat):
    """A name left as it is, to merge with MP3's: a C++ name (?...) or the compiler's constant (__real@..., ??_C@...
    strings) in a COMDAT of copies, C++ inline code and the static data it holds. A C name is the guest's own even there:
    clang-cl makes every recompiled function a COMDAT of copies too (N64Recomp's RECOMP_FUNC is extern inline and
    weak), the game's __os..._recomp among them. On the page a C++ name is _Z..., and the compiler's constants are each
    object's own."""
    return comdat and (name.startswith(("?", "_Z")) or "@" in name)


def guest_settings(prefix):
    """{the guest's switch: MP3's} from tools/guest_settings.txt, for this guest."""
    settings = {}
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "guest_settings.txt")) as f:
        for line in f:
            words = line.split()
            if len(words) == 3 and words[0] == prefix:
                settings[words[1]] = words[2]
    return settings


def main():
    p, out, objs = sys.argv[1] + "_", sys.argv[2], sys.argv[3:]
    settings = guest_settings(sys.argv[1])
    defined, own, called = set(), {}, set()
    for obj in objs:
        for name, is_def, comdat in symbols(obj):
            if is_def and not kept(name, comdat):
                defined.add(name)
            if not is_def:
                called.add(name)
            if is_def and (name == "mp_survey_goto" or name in settings):
                if name in own:
                    sys.exit(f"coff_names.py: {name} defined twice: {own[name]}, {obj}")
                own[name] = obj
    for name in ["mp_survey_goto", *settings]:
        if name not in own:
            sys.exit(f"coff_names.py: no object defines {name}")
    for name in settings:
        if name not in called:
            sys.exit(f"coff_names.py: no call of {name} left to MP3's")
    renames = {name: p + name for name in defined}
    for want in ("register_overlays", "register_patches", "recomp_entrypoint", "get_entrypoint_address",
                 "aspMain_run", "init_netplay", "set_play_aspect_source"):
        # On the page: _Z, the name's length and the name, in a namespace or not, then its parameters.
        cxx = re.compile(rf"\?{want}@|_Z(N.*?)?{len(want)}{want}(E|v|P|R|K|[a-z])")
        found = sorted(n for n in defined if n == want or cxx.match(n))
        if len(found) != 1:
            sys.exit(f"coff_names.py: '{want}' is not one function: {found}")
        renames[found[0]] = p + want
        print(f"  {found[0]} -> {p}{want}")
    os.makedirs(out, exist_ok=True)

    def write_map(file, names):
        path = f"{out}/{file}"
        with open(path, "w") as f:
            f.writelines(f"{a} {b}\n" for a, b in sorted(names.items()))
        return path

    # The hook called by combined.cpp's name, and each switch called as MP3's.
    rest = dict(renames, mp_survey_goto=p + "goto_hook")
    for name, mp3_name in settings.items():
        rest.pop(name, None)
        if name != mp3_name:
            rest[name] = mp3_name
        print(f"  {name} -> MP3's {mp3_name}")
    names_map = write_map("names.txt", rest)
    # An object defining some of them: survey.cpp's hook, and each switch it defines <prefix>_<name>, left unused.
    maps = {}
    for n, obj in enumerate(sorted(set(own.values()))):
        mine = {name: p + ("survey_goto" if name == "mp_survey_goto" else name) for name, o in own.items() if o == obj}
        maps[obj] = write_map(f"own_{n}.txt", {**rest, **mine})
    with open(os.path.join(out, "maps.txt"), "w") as f:
        f.writelines(f"{maps.get(obj, names_map)}\n" for obj in objs)
    print(f"  {len(defined)} names renamed {p}*; defined apart: " +
          ", ".join(f"{n} ({o})" for n, o in sorted(own.items())))


main()
