"""Keep the MO2 package rooted at Data. Do not bundle fixtures or game files."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED


def package(path):
    files = {
        "F4SE/Plugins/F3dialog.dll": "build/F3dialog.dll",
    }
    with ZipFile(path, "w") as z:
        for destination, source in files.items():
            z.writestr(ZipInfo(destination), Path(source).read_bytes(), ZIP_DEFLATED, compresslevel=9)
    with ZipFile(path) as z:
        if z.testzip() or z.namelist() != list(files):
            raise ValueError("Invalid mod archive")


if __name__ == "__main__":
    package(sys.argv[1])
