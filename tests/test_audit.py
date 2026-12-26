from pathlib import Path
import struct
import tempfile
import unittest
import zlib

from tools.audit import audit, fields


def u32(number):
    return struct.pack("<I", number)


def field(tag, data):
    return struct.pack("<4sH", tag, len(data)) + data


def record(tag, data, form, flags=0):
    if flags & 0x40000:
        data = u32(len(data)) + zlib.compress(data)
    return struct.pack("<4sIII8x", tag, len(data), flags, form) + data


def group(kind, parent, data):
    return struct.pack("<4sIII8x", b"GRUP", len(data)+24, parent, kind) + data


def archive(path, files):
    names = bytearray()
    entries = bytearray()
    payload = bytearray()
    base = 24 + 36 * len(files)
    for name, data in files.items():
        names += struct.pack("<H", len(name)) + name
        entries += struct.pack("<16xQII4x", base+len(payload), 0, len(data))
        payload += data
    header = struct.pack("<4sI4sIQ", b"BTDX", 8, b"GNRL", len(files), base+len(payload))
    path.write_bytes(header + entries + payload + names)


class AuditTest(unittest.TestCase):
    def test_player_action_only(self):
        scene = field(b"ANAM", b"\x03\x00") + field(b"PTOP", u32(10))
        scene += field(b"ANAM", b"\x05\x00") + field(b"PTOP", u32(20))
        line = field(b"TRDA", bytes(4)+b"\x01") + field(b"NAM1", u32(91))
        player = record(b"INFO", field(b"DNAM", u32(42)), 1, 0x40000)
        player += record(b"INFO", field(b"ENAM", b"\x02\0") + line, 2)
        player += record(b"INFO", field(b"DNAM", u32(900)), 3)
        player += record(b"INFO", b"", 4, 0x40)
        children = record(b"SCEN", scene, 11) + group(7, 10, player)
        children += group(7, 20, record(b"INFO", line, 42))
        blob = group(0, int.from_bytes(b"QUST", "little"), children)
        table = u32(1) + u32(8) + u32(91) + u32(0) + u32(4) + b"Hi!\0"
        with tempfile.TemporaryDirectory() as folder:
            base = Path(folder)
            master = base / "Fallout4.esm"
            master.write_bytes(blob)
            archive(base / "Fallout4 - Interface.ba2", {b"STRINGS\\Fallout4_en.ILSTRINGS": table})
            archive(base / "Fallout4 - Voices.ba2", {
                b"sound/voice/fallout4.esm/playervoicemale01/0000002a_1.fuz": b""})
            counts = audit(master, "en")
            self.assertEqual(counts["candidates"], 3)
            self.assertEqual(counts["random"], 1)
            self.assertEqual(counts["resolved"], 2)
            self.assertEqual(counts["variantsResolved"], 1)
            self.assertEqual(counts["shared"], 1)
            self.assertEqual(counts["unresolved"], 1)
            self.assertEqual(counts["anyVoice"], 1)
            self.assertEqual(counts["bothVoices"], 0)

    def test_extended_length(self):
        blob = field(b"XXXX", u32(4)) + field(b"NAM1", b"") + u32(15)
        self.assertEqual(list(fields(blob))[-1], (b"NAM1", u32(15)))
