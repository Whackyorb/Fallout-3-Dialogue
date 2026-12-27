import configparser
import json
from pathlib import Path
import shlex
import unittest
from zipfile import ZipFile


class ReleaseTest(unittest.TestCase):
    def test_release(self):
        with ZipFile("dist/F3dialog-0.3.0.zip") as package:
            self.assertEqual(package.namelist(), ["F4SE/Plugins/F3dialog.dll",
                "MCM/Config/F3dialog/config.json", "MCM/Config/F3dialog/settings.ini",
                "Scripts/F3dialogReset.pex"])
            config = json.loads(package.read(package.namelist()[1]))
            self.assertEqual(config["modName"], "F3dialog")
            ini = configparser.ConfigParser()
            ini.optionxform = str
            ini.read_string(package.read(package.namelist()[2]).decode())
            self.assertNotIn("pages", config)
            controls = config["content"][:-1]
            reset = config["content"][-1]
            self.assertEqual(reset["type"], "button")
            self.assertEqual(reset["text"], "Reset to defaults")
            self.assertEqual(reset["action"], {"type": "CallGlobalFunction", "script": "F3dialogReset",
                                                "function": "Reset", "params": []})
            self.assertEqual([item["id"] for item in controls], [k+":Main" for k in ini["Main"]])
            self.assertEqual(len(controls), 11)
            self.assertEqual(ini["Main"]["sText"], "255,255,255")
            self.assertEqual(ini["Main"]["sHighlight"], "255,255,255")
            self.assertTrue({"bOriginalCase", "bCustomColors", "iOpacity", "iMenuOpacity"}.isdisjoint(ini["Main"]))
            for item in controls:
                self.assertTrue(item["text"].strip())
                self.assertTrue(item["help"].strip())
                key = item["id"].split(":")[0]
                opts = item["valueOptions"]
                if key.startswith("s"):
                    self.assertEqual(item["type"], "textinput")
                    self.assertEqual(opts, {"sourceType": "ModSettingString"})
                    rgb = [int(c) for c in ini["Main"][key].split(",")]
                    self.assertEqual(len(rgb), 3)
                    self.assertTrue(all(0 <= c <= 255 for c in rgb))
                    continue
                default = ini.getint("Main", key)
                if key == "iCapitalisation":
                    self.assertEqual(item["type"], "stepper")
                    self.assertEqual(item["text"], "Capitalisation")
                    self.assertEqual(opts, {"sourceType": "ModSettingInt", "options": ["ALL CAPS", "Original"]})
                    self.assertEqual(default, 0)
                elif key.startswith("b"):
                    self.assertEqual(item["type"], "switcher")
                    self.assertEqual(opts["sourceType"], "ModSettingBool")
                    self.assertEqual(default, int(key == "bIcons"))
                else:
                    self.assertEqual(item["type"], "slider")
                    self.assertEqual(set(opts), {"sourceType", "min", "max", "step"})
                    self.assertEqual(opts["sourceType"], "ModSettingInt")
                    self.assertIn(default, range(opts["min"], opts["max"]+1, opts["step"]))
            self.assertIsNone(package.testzip())
            dll = package.read("F4SE/Plugins/F3dialog.dll")
            self.assertEqual(dll[:2], b"MZ")
            self.assertNotIn(b"AddVectoredExceptionHandler", dll)
            self.assertIn(b"F4SEPlugin_Load\0", dll)
            self.assertIn(b"F4SEPlugin_Version\0", dll)
            for marker in (b"F3dialog.log", b"F3dialog.trace", b"F3dialog.audit", b"F3dialog.debug",
                           b"CreateFileA", b"WriteFile", b"GetFileAttributesA"):
                self.assertNotIn(marker, dll)
            self.assertNotIn(b"root.Menu_mc.FadeHolder_mc.alpha\0", dll)
            self.assertIn(b"root.Menu_mc.FadeHolder_mc.visible\0", dll)
            for feature in (b"iMenuOpacity", b"iOpacity", b"bCustomColors", b".swf", b"flash.display.Loader", b"flash.net.URLRequest", b"addChild"):
                self.assertNotIn(feature, dll)
            for slot in (b"Positive", b"Negative", b"Neutral", b"Question"):
                self.assertIn(b"root.Menu_mc.FadeHolder_mc." + slot +
                              b".Holder.Button_mc.textField_tf.wordWrap\0", dll)

    def test_reset(self):
        with ZipFile("dist/F3dialog-0.3.0.zip") as package:
            script = package.read("Scripts/F3dialogReset.pex")
            self.assertEqual(script[:8], bytes.fromhex("de c0 57 fa 03 09 02 00"))
            self.assertIn(b"F3dialogReset.psc", script)
            self.assertEqual(script[8:39], bytes(8) + b"\x11\x00F3dialogReset.psc" + bytes(4))
            ini = package.read("MCM/Config/F3dialog/settings.ini").decode()
        # Match the actual compiler output to every packaged default, including type.
        asm = Path("build/reset/F3dialogReset.pas").read_text()
        self.assertIn(".function Reset static", asm)
        calls = [shlex.split(line) for line in asm.splitlines() if line.strip().startswith("CALLSTATIC ")]
        self.assertTrue(all(call[1].lower() == "mcm" for call in calls))
        expected = []
        for setting in ini.splitlines()[1:]:
            key, value = setting.split("=", 1)
            kind = {"b": "Bool", "i": "Int", "s": "String"}[key[0]]
            if kind == "Bool":
                value = str(bool(int(value)))
            self.assertIn((key + ":Main").encode(), script)
            expected.append(["SetModSetting" + kind, "::nonevar", "F3dialog", key + ":Main", value])
        expected.append(["RefreshMenu", "::nonevar"])
        self.assertEqual([call[2:] for call in calls], expected)

    def test_diagnostics(self):
        with ZipFile("dist/F3dialog-0.3.0-diag.zip") as z:
            self.assertNotIn("F4SE/f4se.ini", z.namelist())
            self.assertIn("F4SE/Plugins/F3dialog.mcmdebug", z.namelist())
            self.assertIn(b"AddVectoredExceptionHandler", z.read("F4SE/Plugins/F3dialog.dll"))
            with ZipFile("dist/F3dialog-0.3.0.zip") as release:
                for name in release.namelist()[1:]:
                    self.assertEqual(z.read(name), release.read(name))
            self.assertFalse(any(name.endswith(".swf") for name in z.namelist()))
