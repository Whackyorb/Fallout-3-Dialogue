"""Package the plugin without game assets or settings."""
from pathlib import Path
from shutil import which
from subprocess import check_output
import sys
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
from zlib import crc32


def compact_release(path, plugin, source, data, compressor):
    # Zopfli produces a standard Deflate stream. Use zipfile for both the
    # local header and the central directory without compressing it twice.
    compressed = check_output([compressor, "-c", "--deflate", source])
    entry = ZipInfo(plugin)
    entry.compress_type = ZIP_DEFLATED
    entry.file_size = len(data)
    entry.compress_size = len(compressed)
    entry.CRC = crc32(data)
    entry.header_offset = 0
    with open(path, "wb") as output:
        output.write(entry.FileHeader())
        output.write(compressed)
        with ZipFile(output, "w") as archive:
            archive.filelist.append(entry)


def package(path, diagnostics=False):
    folder = Path("build/diagnostics" if diagnostics else "build")
    source = folder / "F3dialog.dll"
    plugin = "F4SE/Plugins/F3dialog.dll"
    files = {plugin: source.read_bytes()}
    if diagnostics:
        files["F4SE/Plugins/F3dialog.debug"] = b""
    if not diagnostics and (compressor := which("zopfli")):
        compact_release(path, plugin, source, files[plugin], compressor)
    else:
        with ZipFile(path, "w") as z:
            for destination, data in files.items():
                z.writestr(ZipInfo(destination), data, ZIP_DEFLATED, compresslevel=9)
    with ZipFile(path) as z:
        if z.namelist() != list(files) or any(z.read(name) != data for name, data in files.items()):
            raise ValueError("Invalid mod archive")


if __name__ == "__main__":
    package(sys.argv[1], "--diagnostics" in sys.argv[2:])
