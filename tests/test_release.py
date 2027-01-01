from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import unittest


class ReleaseTest(unittest.TestCase):
    def test_native_hud_packages(self):
        plugin = "F4SE/Plugins/F3dialog.dll"
        for diagnostic in [False, True]:
            suffix = "-diag" if diagnostic else ""
            folder = Path("build/diagnostics" if suffix else "dist")
            with self.subTest(diagnostic=diagnostic), ZipFile(folder / f"F3dialog-0.5.0{suffix}.zip") as archive:
                self.assertIsNone(archive.testzip())
                files = [plugin]
                if diagnostic:
                    files.append("F4SE/Plugins/F3dialog.debug")
                self.assertEqual(archive.namelist(), files)
                dll = archive.read(plugin)
                self.assertEqual(archive.getinfo(plugin).compress_type, ZIP_DEFLATED)
                build = Path("build/diagnostics" if diagnostic else "build")
                self.assertEqual(dll, (build / "F3dialog.dll").read_bytes())
                self.assertEqual(dll[:2], b"MZ")
                for marker in [b"F4SEPlugin_Load", b"F4SEPlugin_Version", b"Workshop_CaravanMenu.swf",
                               b"BSScrollingList::playFocusSound", b"UIMenuFocus", b"UIMenuOK",
                               b"BSScrollingList::itemPress", b"CaravanList_mc", b"Shared.AS3.BSUIComponent",
                               b"UpdateBrackets", b"bracketLineWidth", b"SpeechChallengeAnim_mc.transform.colorTransform",
                               b"HUDMenu.swf", b"ItemName_tf", b"SelectionIndicator_mc", b"CompareStringOrdinal",
                               b"SpeakerName_tf", b"SubtitleText_tf", b"root.addEventListener",
                               b".transform.colorTransform", b"swatch.greenMultiplier",
                               b".bUseShadedBackground", b".addChild", b"InvalidateData", b"ProcessUserEvent"]:
                    self.assertTrue(marker in dll, marker)
                for marker in [b"IconHolderInstance", b"$Controller_Buttons", b"BSScrollingList::selectionChange",
                               b"$MAIN_Font_Bold", b"<font ", b"flash.text.TextField", b"flash.text.TextFormat", b"uiPlatform",
                               b"F3Dialogue.swf", b"MainMenu.swf", b"loadBytes", b".graphics.",
                               b"onApplyColorChange", b"BracketContainer_mc", b"ShadedBackground_mc", b"ShadedBackgroundMethod",
                               b"MCM", b"mcm.dll", b"GetPrivateProfile", b"iBoxStyle", b"iTransparency"]:
                    self.assertFalse(marker in dll, marker)
                for marker in [b"__C_specific_handler", b"AddVectoredExceptionHandler", b"F3dialog.log", b"F3dialog-faults.log",
                               b"F3dialog.debug", b"CreateFileA", b"WriteFile", b"hud-page", b"wheel-fallback"]:
                    self.assertEqual(marker in dll, diagnostic)
