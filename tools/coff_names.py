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
#   coff_names.py <prefix> <map dir> <object>...
#
# Writes <map dir>/names.txt, llvm-objcopy --redefine-syms' map for every object, and <map dir>/survey.txt for the one
# that defines mp_survey_goto (the game's src/game/survey.cpp). Five names get the names src/combined.cpp calls them by,
# as on Linux: register_overlays, register_patches, recomp_entrypoint, get_entrypoint_address and aspMain_run, each
# found as one defined function (a C name or an MSVC C++ one, ?name@...). The game's hook mp_survey_goto is
# <prefix>_survey_goto where survey.cpp defines it, and <prefix>_goto_hook where the recompiled code calls it
# (combined.cpp's).
import os
import re
import struct
import sys

COMDAT = 0x1000
STATIC, EXTERNAL, WEAK_EXTERNAL = 3, 2, 105
BIGOBJ_CLASS = bytes.fromhex("c7a1bad1eebaa94baf20faf66aa4dcb8")


def symbols(path):
    """(name, defined, merged) of each external symbol of a COFF object, regular or /bigobj: merged, a COMDAT
    the linker keeps one of (an inline function, a template, the static data they hold)."""
    data = open(path, "rb").read()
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
    weak), the game's __os..._recomp among them."""
    return comdat and (name.startswith("?") or "@" in name)


def main():
    p, out, objs = sys.argv[1] + "_", sys.argv[2], sys.argv[3:]
    defined, survey = set(), None
    for obj in objs:
        for name, is_def, comdat in symbols(obj):
            if is_def and not kept(name, comdat):
                defined.add(name)
            if is_def and name == "mp_survey_goto":
                if survey:
                    sys.exit(f"coff_names.py: mp_survey_goto defined twice: {survey}, {obj}")
                survey = obj
    if not survey:
        sys.exit("coff_names.py: no object defines mp_survey_goto")
    renames = {name: p + name for name in defined}
    for want in ("register_overlays", "register_patches", "recomp_entrypoint", "get_entrypoint_address",
                 "aspMain_run"):
        found = sorted(n for n in defined if n == want or re.match(r"\?" + want + "@", n))
        if len(found) != 1:
            sys.exit(f"coff_names.py: '{want}' is not one function: {found}")
        renames[found[0]] = p + want
        print(f"  {found[0]} -> {p}{want}")
    os.makedirs(out, exist_ok=True)
    renames["mp_survey_goto"] = p + "goto_hook"
    with open(os.path.join(out, "names.txt"), "w") as f:
        f.writelines(f"{a} {b}\n" for a, b in sorted(renames.items()))
    renames["mp_survey_goto"] = p + "survey_goto"
    with open(os.path.join(out, "survey.txt"), "w") as f:
        f.writelines(f"{a} {b}\n" for a, b in sorted(renames.items()))
    print(f"  {len(defined)} names renamed {p}*; survey.cpp: {survey}")


main()
