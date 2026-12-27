"""Build a reproducible MO2 archive. Never overwrite MCM user settings."""
import csv
import json
from pathlib import Path
import struct
import sys
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED


def mcm_files():
    content = []
    defaults = ["[Main]"]
    for line in Path("src/settings.h").read_text().splitlines():
        if not line.startswith(" X("):
            continue
        key, initial, low, high, step, label, help_text = next(csv.reader([line[3:line.rindex(")")]]))
        if step == "-2":
            kind = "stepper"
            options = {"sourceType": "ModSettingInt", "options": ["ALL CAPS", "Original"]}
        elif step == "-1":
            kind = "textinput"
            options = {"sourceType": "ModSettingString"}
            initial = ",".join(str(c) for c in int(initial, 16).to_bytes(3, "big"))
            help_text += " Enter RGB (255, 215, 100) or hex (#FFD764)."
        elif step == "0":
            kind = "switcher"
            options = {"sourceType": "ModSettingBool"}
        else:
            kind = "slider"
            # MCM casts controls with "precision" to text inputs, even for zero.
            options = {"sourceType": "ModSettingInt", "min": int(low), "max": int(high), "step": int(step)}
        content.append({"type": kind, "id": key + ":Main",
                        "text": label, "help": help_text, "valueOptions": options})
        defaults.append(key + "=" + initial)
    if len(content) != 11:
        raise ValueError("Incomplete MCM settings")
    content.append({"type": "button", "text": "Reset to defaults",
                    "help": "Restore all Fallout 3 Dialogue settings.",
                    "action": {"type": "CallGlobalFunction", "script": "F3dialogReset",
                               "function": "Reset", "params": []}})
    config = {"modName": "F3dialog", "displayName": "Fallout 3 Dialogue", "content": content}
    return {"MCM/Config/F3dialog/config.json": json.dumps(config, indent=2).encode(),
            "MCM/Config/F3dialog/settings.ini": ("\r\n".join(defaults) + "\r\n").encode()}


def reset_script():
    # PEX headers contain the compiler's timestamp, source path, user and host.
    # Strip machine-specific metadata without changing the script itself.
    data = Path("build/reset/F3dialogReset.pex").read_bytes()
    if data[:8] != struct.pack("<IBBH", 0xFA57C0DE, 3, 9, 2):
        raise ValueError("Expected a Fallout 4 Papyrus script")
    offset = 16
    for _ in range(3):
        offset += 2 + struct.unpack_from("<H", data, offset)[0]
    filename = b"F3dialogReset.psc"
    return data[:8] + struct.pack("<QH", 0, len(filename)) + filename + bytes(4) + data[offset:]


def package(path, diagnostics=False):
    folder = Path("build/diagnostics" if diagnostics else "build")
    files = {"F4SE/Plugins/F3dialog.dll": (folder / "F3dialog.dll").read_bytes(), **mcm_files(),
             "Scripts/F3dialogReset.pex": reset_script()}
    if diagnostics:
        files["F4SE/Plugins/F3dialog.debug"] = b""
        files["F4SE/Plugins/F3dialog.mcmdebug"] = b""
    with ZipFile(path, "w") as z:
        for destination, data in files.items():
            z.writestr(ZipInfo(destination), data, ZIP_DEFLATED, compresslevel=9)
    with ZipFile(path) as z:
        if z.testzip() or z.namelist() != list(files):
            raise ValueError("Invalid mod archive")


if __name__ == "__main__":
    package(sys.argv[1], "--diagnostics" in sys.argv[2:])
