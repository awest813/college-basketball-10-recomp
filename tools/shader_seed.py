#!/usr/bin/env python3
"""Makes src/shader_seed.inc, the list src/shader_seed.cpp fills a new shader cache from.

  python tools/shader_seed.py --image <dump> <cache folder>...
  python tools/shader_seed.py --image <dump> --check

Each cache folder is an app.cache_root the game ran with (out/cache, ...). The list has every
pipeline those runs drew with, on either renderer, and where each of their shaders is in the game's
own files: the file, the offset, the size, and the words that differ there because Direct3D on the
console fills them in when the game runs. Those are all in vertex fetch instructions (stream,
register, format, component order, offset and stride, from the game's vertex layout), or zeros that
pad the end. A shader that differs from the files anywhere else is left out, so no shader code goes
into the list. --check proves that for the list as it is, and that it still rebuilds every shader.
The dump is the loaded game image, which holds a few of the shaders: start the game once with
NCAABB10_IMAGE_DUMP=<file>.

Needs the game files in assets/. Run it again after touring more of the game, with the old and the
new cache folders; it replaces the list.
"""
import argparse
import collections
import pathlib
import re
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
ARCHIVES = ("boot1.big", "data1.big")
MAX_PATCHES = 32  # Dwords. More means the match is not the shader's source.
# The cache files per renderer: shader file, pipeline file, bytes per pipeline record.
RENDERERS = {
    "D3D12": ("454108C3.xsh", "454108C3.rtv.d3d12.xpso", 72),
    "Vulkan": ("454108C3.vk.xsh", "454108C3.fbo.vk.xpso", 68),
}


def unpack(data):
    """EA's RefPack (0x10FB), as src/shader_seed.cpp does it."""
    assert data[0] == 0x10 and data[1] == 0xFB
    size, p, out = int.from_bytes(data[2:5], "big"), 5, bytearray()
    while True:
        a = data[p]
        if a < 0x80:
            literal, length = a & 3, ((a >> 2) & 7) + 3
            back, p = ((a & 0x60) << 3) + data[p + 1] + 1, p + 2
        elif a < 0xC0:
            literal, length = data[p + 1] >> 6, (a & 0x3F) + 4
            back, p = ((data[p + 1] & 0x3F) << 8) + data[p + 2] + 1, p + 3
        elif a < 0xE0:
            literal, length = a & 3, ((a & 0xC) << 6) + data[p + 3] + 5
            back, p = ((a & 0x10) << 12) + (data[p + 1] << 8) + data[p + 2] + 1, p + 4
        else:
            literal, length, back, p = (((a & 0x1F) << 2) + 4 if a < 0xFC else a & 3), 0, 0, p + 1
        out += data[p:p + literal]
        p += literal
        for _ in range(length):
            out.append(out[-back])
        if a >= 0xFC:
            assert len(out) == size
            return bytes(out)


def effects(archive):
    """The .fx2 files of a BIG4 archive, as (name, unpacked bytes)."""
    with open(archive, "rb") as f:
        _, _, count, header = struct.unpack(">4sIII", f.read(16))
        table, at = f.read(header), 0
        for _ in range(count):
            offset, size = struct.unpack_from(">II", table, at)
            end = table.index(b"\0", at + 8)
            name, at = table[at + 8:end].decode("latin-1"), end + 1
            if name.endswith(".fx2"):
                f.seek(offset)
                yield name, unpack(f.read(size))


def read_shaders(path):
    """{hash: (is pixel shader, microcode)} and the file's header."""
    data, at, out = path.read_bytes(), 8, {}
    while at + 12 <= len(data):
        key, word = struct.unpack_from("<QI", data, at)
        size = (word & 0x7FFFFFFF) * 4
        if at + 12 + size > len(data):
            break
        out[key] = (word >> 31, data[at + 12:at + 12 + size])
        at += 12 + size
    return out, data[:8]


def fetch_words(code):
    """The dwords of a shader's vertex fetch instructions, and where its last instruction ends."""
    words = struct.unpack(f">{len(code) // 4}I", code)
    fetches, end, first, at = set(), 0, len(words), 0
    while at + 2 < first:  # Control flow: two 48-bit instructions in three dwords, up to the first
        low, middle, high = words[at:at + 3]  # instruction that they run.
        at += 3
        for flow in (low | (middle & 0xFFFF) << 32, middle >> 16 | high << 16):
            if flow >> 44 not in (1, 2, 3, 4, 5, 6, 13, 14):  # The exec kinds.
                continue
            address, count, sequence = flow & 0xFFF, flow >> 12 & 7, flow >> 16 & 0xFFF
            for i in range(count):
                start = (address + i) * 3
                first, end = min(first, start), max(end, start + 3)
                if sequence >> i * 2 & 1 and start < len(words) and words[start] & 0x1F == 0:
                    fetches.update(range(start, start + 3))
    return fetches, end


def only_fills(code, patches):
    """Whether every dword of the patches is Direct3D's to fill in, or padding."""
    fetches, end = fetch_words(code)
    return all(i in fetches or (i >= end and value == 0) for i, value in patches)


def find(shaders, sources):
    """{hash: (source index, offset, [(dword, value)])}, the closest place for each shader."""
    windows = collections.defaultdict(list)  # 12 bytes of a shader -> (hash, dword)
    for key, (_, code) in shaders.items():
        for i in range(len(code) // 4 - 2):
            windows[code[i * 4:i * 4 + 12]].append((key, i))
    windows = {w: users for w, users in windows.items() if w != bytes(12)}
    votes = collections.defaultdict(collections.Counter)
    for index, (_, data) in enumerate(sources):
        for at in range(0, len(data) - 11, 4):
            for key, i in windows.get(data[at:at + 12], ()):
                if at >= i * 4:
                    votes[key][(index, at - i * 4)] += 1
    found = {}
    for key, (_, code) in shaders.items():
        best = None
        for (index, offset), _ in votes[key].most_common(40):
            there = sources[index][1][offset:offset + len(code)]
            if len(there) != len(code):
                continue
            patches = [(i, struct.unpack_from("<I", code, i * 4)[0])
                       for i in range(len(code) // 4) if code[i * 4:i * 4 + 4] != there[i * 4:i * 4 + 4]]
            if (best is None or len(patches) < len(best[2])) and only_fills(code, patches):
                best = (index, offset, patches)
        if best and len(best[2]) <= MAX_PATCHES:
            found[key] = best
    return found


def fnv1a(data):
    value = 0x811C9DC5
    for byte in data:
        value = ((value ^ byte) * 0x01000193) & 0xFFFFFFFF
    return value


def table(name, kind, rows, per_line):
    lines = [", ".join(rows[i:i + per_line]) + "," for i in range(0, len(rows), per_line)]
    return f"constexpr {kind} {name}[] = {{\n" + "".join(f"    {line}\n" for line in lines) + "};\n"


def read_sources(args):
    """[(name, bytes)]: the game image, named "", and every effect as "archive|name"."""
    sources = [("", args.image.read_bytes())]
    for archive in ARCHIVES:
        sources += [(f"{archive}|{name}", data) for name, data in effects(args.assets / archive)]
    return sources


def check(args):
    """Rebuilds every shader of the list as the game does, and checks what is filled in."""
    text, sources = args.out.read_text(encoding="utf-8"), dict(read_sources(args))
    names = [n.replace("\\\\", "\\") for n in re.findall(r'^    "(.*)",$', text, re.M)]
    fills = [(int(i), int(v, 16)) for i, v in re.findall(r"\{(\d+), (0x[0-9A-F]{8})\}", text)]
    shaders = [[int(v, 0) for v in row.split(", ")]
               for row in re.findall(r"^    \{(0x[0-9A-F]{16}, .*)\},$", text, re.M)]
    bad = 0
    for key, checksum, offset, dwords, effect, _, first, count in shaders:
        code = bytearray(sources[names[effect] if effect >= 0 else ""][offset:offset + dwords * 4])
        patches = fills[first:first + count]
        for i, value in patches:
            struct.pack_into("<I", code, i * 4, value)
        rebuilt, clean = fnv1a(code) == checksum, only_fills(code, patches)
        if not rebuilt or not clean:
            bad += 1
            print(f"{key:016X}: " + ("has words that are not Direct3D's" if rebuilt else "does not match"))
    print(f"{len(shaders)} shaders, {sum(s[3] for s in shaders)} dwords, {len(fills)} filled in; {bad} bad")
    return 1 if bad or not shaders or sum(s[7] for s in shaders) != len(fills) else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("caches", nargs="*", type=pathlib.Path)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--image", type=pathlib.Path, required=True)
    parser.add_argument("--assets", type=pathlib.Path, default=ROOT / "assets")
    parser.add_argument("--out", type=pathlib.Path, default=ROOT / "src" / "shader_seed.inc")
    args = parser.parse_args()
    if args.check:
        sys.exit(check(args))
    if not args.caches:
        parser.error("give the cache folders to read, or --check")

    shaders, headers, pipelines = {}, {}, {}
    for renderer, (shader_name, pipeline_name, size) in RENDERERS.items():
        pipelines[renderer] = {}
        for cache in args.caches:
            folder = cache / "shaders" / "shareable"
            if not (folder / shader_name).is_file() or not (folder / pipeline_name).is_file():
                continue
            read, shader_header = read_shaders(folder / shader_name)
            data = (folder / pipeline_name).read_bytes()
            header = (shader_header, data[:12])
            if headers.setdefault(renderer, header) != header:
                sys.exit(f"{folder}: made by another version of the SDK than the first cache folder")
            shaders.update(read)
            for at in range(12, len(data) - size + 1, size):
                pipelines[renderer][data[at:at + size]] = None
    sources = read_sources(args)
    found = find(shaders, sources)

    # Only pipelines whose shaders were found, and only the shaders they use.
    used = set()
    for renderer, records in pipelines.items():
        keep = []
        for record in records:
            vertex, pixel = struct.unpack_from("<Q8xQ", record, 8)
            if vertex in found and (not pixel or pixel in found):
                keep.append(record)
                used |= {vertex, pixel} - {0}
        print(f"{renderer}: {len(keep)} of {len(records)} pipelines")
        pipelines[renderer] = keep
    print(f"{len(used)} shaders, {len(set(shaders) - set(found))} not found, "
          f"at most {max(len(found[k][2]) for k in used)} words filled in")

    order = {index: i for i, index in enumerate(sorted({found[k][0] for k in used} - {0}))}
    rows, patches = [], []
    for key in sorted(used, key=lambda k: (found[k][0], found[k][1], k)):
        index, offset, changed = found[key]
        pixel, code = shaders[key]
        rows.append(f"{{0x{key:016X}, 0x{fnv1a(code):08X}, 0x{offset:X}, {len(code) // 4}, "
                    f"{order.get(index, -1)}, {pixel}, {len(patches)}, {len(changed)}}}")
        patches += [f"{{{i}, 0x{value:08X}}}" for i, value in changed]
    words = lambda data: [f"0x{w:08X}" for w in struct.unpack(f"<{len(data) // 4}I", data)]
    text = ("// Made by tools/shader_seed.py. Where the game's files have each shader, and the pipelines\n"
            "// that use them; no shader code (--check proves it). See src/shader_seed.cpp.\n\n")
    text += table("kEffects", "const char*", ['"' + sources[i][0].replace("\\", "\\\\") + '"' for i in order], 1)
    text += "\n// Hash, checksum, offset, dwords, effect (-1: the game image), pixel shader, first fill, fills.\n"
    text += table("kShaders", "ShaderSeed", rows, 1)
    text += "\n// The vertex fetch words Direct3D fills in: dword, value (little endian).\n"
    text += table("kFills", "Fill", patches, 6)
    for renderer, records in pipelines.items():
        text += f"\n// {len(records)} pipelines, {RENDERERS[renderer][2]} bytes each.\n"
        text += table(f"k{renderer}ShaderHeader", "uint32_t", words(headers[renderer][0]), 2)
        text += table(f"k{renderer}PipelineHeader", "uint32_t", words(headers[renderer][1]), 3)
        text += table(f"k{renderer}Pipelines", "uint32_t", words(b"".join(records)), 9)
    args.out.write_text(text, encoding="utf-8", newline="\n")
    print(f"{args.out}: {len(text) // 1024} KB")


if __name__ == "__main__":
    main()
