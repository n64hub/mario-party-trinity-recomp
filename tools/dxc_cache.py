#!/usr/bin/env python3
"""Runs a build's custom command (the launcher cmake/shader_cache.cmake gives each one), a shader's through a cache.

A custom command of the Linux build may be rt64's shader compiler, dxc-linux: 75 shaders in each of the games' builds,
each run twice, first with -MF for a depfile of what the shader includes, then for the shader. With $DXC_CACHE a folder
(tools/build.sh's), what a run writes is kept there by the compiler, the arguments (paths relative to the build dir, so
any checkout's are the same) and the content of every file the shader read, and a run made before is copied from there.
Which files it read comes from the depfile, so the first run says what the second is looked up by. This is the Windows
image's dxc-wine (tools/docker/Dockerfile.windows), whose cache it may share: the compiler is in the name of each file.

Every other command, and a shader's where anything of this is missing, runs as it is.
"""
import os, sys

# The command as CMake writes it: VAR=value words first (dxc-linux's LD_LIBRARY_PATH), then the program.
words = sys.argv[1:]
n = next((i for i, w in enumerate(words) if not w.partition("=")[0].isidentifier() or "=" not in w), len(words))
env = dict(os.environ, **dict(w.split("=", 1) for w in words[:n]))
command = words[n:]
cache, cwd = os.environ.get("DXC_CACHE"), os.getcwd()
if not cache or not command or os.path.basename(command[0]) != "dxc-linux":
    os.execvpe(command[0], command, env)

import hashlib, re  # not before: most commands end above, and a start of Python is most of what a kept shader costs

dxc, args = command[0], command[1:]
dep = args[args.index("-MF") + 1] if "-MF" in args else None
out_file = dep or next((args[i + 1] for i, a in enumerate(args[:-1]) if a in ("/Fo", "-Fo")), None)


def rel(a):
    if a.startswith("-I/"):
        return "-I" + os.path.relpath(a[2:], cwd)
    return os.path.relpath(a, cwd) if a.startswith("/") and "/" in a[1:] else a


def digest(*parts):
    h = hashlib.sha256()
    for p in parts:
        h.update(b"%d:" % len(p) + p)
    return h.hexdigest()


def read(p):
    with open(p, "rb") as f:
        return f.read()


def keep(name, data):
    import tempfile
    try:
        fd, tmp = tempfile.mkstemp(dir=cache)
        with os.fdopen(fd, "wb") as f:
            f.write(data)
        os.replace(tmp, os.path.join(cache, name))
    except OSError as e:  # a full disk, say: the shader itself is made
        print(f"dxc_cache.py: not kept: {e}", file=sys.stderr)


def kept(name):
    path = os.path.join(cache, name)
    try:
        data = read(path)
        os.utime(path)  # tools/build.sh deletes what no build used for 30 days
        return data
    except OSError:
        return None


def compiler():
    """The digest of dxc-linux and the libraries beside it that do its work (35 MB: read once for each checkout's, then
    known by path, size and times, as ccache knows a compiler)."""
    libs = env.get("LD_LIBRARY_PATH", "").split(":")[0]
    files = [dxc] + sorted(os.path.join(libs, f) for f in os.listdir(libs) if ".so" in f)
    stats = [(f, s.st_size, s.st_mtime_ns, s.st_ctime_ns) for f in files for s in [os.stat(f)]]
    name = digest(repr(stats).encode()) + ".dxc"
    known = kept(name)
    if known is None:
        known = digest(*[x for f in files for x in (os.path.basename(f).encode(), read(f))]).encode()
        keep(name, known)
    return known


def deps_of(text):  # a depfile's inputs, relative to the build dir
    names = re.sub(r"\\\r?\n", " ", text).split(": ", 1)[-1]
    return [os.path.relpath(f.replace("\\ ", " "), cwd) for f in re.findall(r"(?:\\ |\S)+", names)]


def result():  # the cache's name for this run's output, None while the files the shader reads aren't known
    names = kept(shader + ".deps")
    try:
        return names and digest(shader.encode(), b"d" if dep else b"o",
                                *[x for f in names.decode().split("\n") for x in (f.encode(), read(f))])
    except OSError:
        return None


try:
    plain = [a for i, a in enumerate(args) if a != "-MF" and (i == 0 or args[i - 1] != "-MF")]
    shader = digest(compiler(), *[rel(a).encode() for a in plain])
except OSError:
    out_file = None
if out_file:
    hit = result()
    data = kept(hit) if hit else None
    if data is not None:
        if dep:
            data = re.sub(rb"@CWD@/((?:\\ |[^\s:])+)",
                          lambda m: os.fsencode(os.path.normpath(os.path.join(cwd, os.fsdecode(m[1])))), data)
        with open(out_file, "wb") as f:
            f.write(data)
        sys.exit(0)
import subprocess
code = subprocess.run(command, env=env).returncode
if code == 0 and out_file and os.path.exists(out_file):
    if dep:
        keep(shader + ".deps", "\n".join(deps_of(os.fsdecode(read(dep)))).encode())
    name = result()
    # A depfile's paths are the checkout's own, so it is kept with each one relative to the build dir.
    if name and dep:
        keep(name, re.sub(rb"/(?:\\ |[^\s:])+", lambda m: b"@CWD@/" + os.fsencode(os.path.relpath(os.fsdecode(m[0]), cwd)),
                          read(dep)))
    elif name:
        keep(name, read(out_file))
sys.exit(code)
