"""Count previews in official PC masters. Never read loose strings or write game text."""
import argparse
from collections import Counter, defaultdict
from pathlib import Path
from struct import unpack_from, iter_unpack
import zlib

MASTERS = ("Fallout4", "DLCRobot", "DLCworkshop01", "DLCCoast",
           "DLCworkshop02", "DLCworkshop03", "DLCNukaWorld")
SLOTS = (b"PTOP", b"NTOP", b"NETO", b"QTOP")


def integer(data, at=0):
    return unpack_from("<I", data, at)[0]


def voice_files(master, language):
    """Index filenames only. The presence of a clip cannot verify the performance."""
    suffix = "Voices" if master.stem == "Fallout4" else f"Voices_{language}"
    archive = master.with_name(f"{master.stem} - {suffix}.ba2")
    if not archive.exists():
        return None
    names = set()
    with archive.open("rb") as f:
        magic, _, kind, count, offset = unpack_from("<4sI4sIQ", f.read(24))
        if (magic, kind) != (b"BTDX", b"GNRL"):
            raise ValueError(f"Unsupported voice archive {archive}")
        f.seek(offset)
        for _ in range(count):
            path = f.read(int.from_bytes(f.read(2), "little")).lower().replace(b"\\", b"/")
            if b"/playervoice" in path:
                names.add(b"/".join(path.rsplit(b"/", 2)[-2:]))
    return names


def strings(archive, name):
    with archive.open("rb") as f:
        magic, version, kind, count, offset = unpack_from("<4sI4sIQ", f.read(24))
        if (magic, kind) != (b"BTDX", b"GNRL") or version not in (1, 7, 8):
            raise ValueError(f"Unsupported BA2 format in {archive}")
        entries = f.read(count * 36)
        f.seek(offset)
        for i in range(count):
            path = f.read(int.from_bytes(f.read(2), "little"))
            if path.lower().replace(b"\\", b"/") == name.encode().lower():
                pos, packed, size = unpack_from("<QII", entries, i * 36 + 16)
                f.seek(pos)
                data = f.read(packed or size)
                if packed:
                    data = zlib.decompress(data)
                if len(data) != size:
                    raise ValueError("Short string table")
                count = integer(data)
                start = 8 + count * 8
                for key, off in iter_unpack("<II", data[8:start]):
                    p = start + off
                    yield key, data[p+4:p+4+integer(data, p)].rstrip(b"\0")
                return
    raise ValueError(f"{name} missing in {archive.name}")


def records(f, end, parent=0):
    while f.tell() < end:
        kind, size, flags, fid = unpack_from("<4sIII", f.read(24))
        if kind == b"GRUP":
            stop = f.tell() - 24 + size
            if stop > end or size < 24:
                raise ValueError("Invalid group size")
            if fid == 0 and flags not in (integer(b"DIAL"), integer(b"SCEN"), integer(b"QUST")):
                f.seek(stop)
            else:
                yield from records(f, stop, flags if fid == 7 else parent)
        elif kind in (b"SCEN", b"INFO") and not flags & 0x20:
            data = f.read(size)
            if flags & 0x40000:
                data = zlib.decompress(data[4:])
            yield kind, fid, parent, flags, data
        else:
            f.seek(size, 1)


def fields(data):
    pos = extended = 0
    while pos < len(data):
        kind, size = unpack_from("<4sH", data, pos)
        pos += 6
        if kind == b"XXXX":
            extended = integer(data, pos)
        else:
            size = extended or size
            extended = 0
            yield kind, data[pos:pos+size]
        pos += size


def audit(master, language):
    name = master.stem
    suffix = "Interface" if name == "Fallout4" else "Main"
    archive = master.with_name(f"{name} - {suffix}.ba2")
    topics, infos = set(), {}
    with master.open("rb") as f:
        for kind, fid, parent, form_flags, data in records(f, master.stat().st_size):
            if kind == b"SCEN":
                # NPC Response Dialogue (type 5) reuses these four tag names.
                action = None
                for key, value in fields(data):
                    if key == b"ANAM":
                        action = int.from_bytes(value, "little")
                    elif action == 3 and key in SLOTS and integer(value):
                        topics.add(integer(value))
            else:
                parts = defaultdict(list)
                for key, value in fields(data):
                    parts[key].append(value)
                flags = int.from_bytes(parts.get(b"ENAM", [b""])[0][:2], "little")
                shared = integer(parts.get(b"DNAM", [bytes(4)])[0])
                if form_flags & 0x40:
                    continue  # INFO group, not a spoken response
                numbers = [item[4] for item in parts[b"TRDA"]]
                infos[fid] = (parent, flags, shared, list(map(integer, parts[b"NAM1"])), numbers)
    if not topics:
        return Counter()
    lines = dict(strings(archive, f"strings/{name}_{language}.ilstrings"))
    voices = voice_files(master, language)
    counts = Counter()
    for fid, (topic, flags, shared, keys, numbers) in infos.items():
        if topic not in topics:
            continue
        counts["candidates"] += 1
        seen = set()
        while shared and shared in infos and shared not in seen and len(seen) < 15:
            seen.add(shared)
            fid = shared
            _, inherited, shared, keys, numbers = infos[fid]
            flags |= inherited
        if flags & 2:
            counts["random"] += 1
        if shared or not keys or any(not lines.get(key, b"").strip() for key in keys):
            counts["unresolved"] += 1
        else:
            counts["resolved"] += 1
            counts["variantsResolved"] += bool(flags & 2)
            counts["shared"] += bool(seen)
            counts["multi"] += len(keys) > 1
            counts["maxBytes"] = max(counts["maxBytes"], len(b" ".join(lines[k] for k in keys)))
            if voices is not None:
                clips = [f"playervoice{voice}01/{fid & 0xffffff:08x}_{n}.fuz".encode()
                         for voice in ("male", "female") for n in numbers]
                counts["bothVoices"] += len(numbers) == len(keys) and all(c in voices for c in clips)
                counts["anyVoice"] += len(numbers) == len(keys) and all(
                    a in voices or b in voices for a, b in zip(clips[::2], clips[1::2]))
    return counts


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data", type=Path, help="original Fallout 4/Data directory")
    parser.add_argument("--language", default="en")
    args = parser.parse_args()
    if not (args.data / "Fallout4.esm").is_file():
        parser.error("Expected Fallout4.esm in Data")
    print("Per-master candidates only. Excludes overrides across files and live conditions.")
    for stem in MASTERS:
        path = args.data / (stem + ".esm")
        if path.exists():
            result = audit(path, args.language)
            print(stem, dict(result))
