import unittest
from zipfile import ZipFile


class ReleaseTest(unittest.TestCase):
    def test_release(self):
        with ZipFile("dist/F3dialog-0.2.0.zip") as package:
            self.assertEqual(package.namelist(), ["F4SE/Plugins/F3dialog.dll"])
            self.assertIsNone(package.testzip())
            dll = package.read("F4SE/Plugins/F3dialog.dll")
            self.assertEqual(dll[:2], b"MZ")
            self.assertIn(b"F4SEPlugin_Load\0", dll)
            self.assertIn(b"F4SEPlugin_Version\0", dll)
            for marker in (b"F3dialog.log", b"F3dialog.trace", b"F3dialog.audit", b"F3dialog.debug",
                           b"CreateFileA", b"WriteFile", b"GetFileAttributesA"):
                self.assertNotIn(marker, dll)
            self.assertNotIn(b"root.Menu_mc.FadeHolder_mc.alpha\0", dll)
            self.assertIn(b"root.Menu_mc.FadeHolder_mc.visible\0", dll)
            for feature in (b".swf", b"flash.display.Loader", b"flash.net.URLRequest", b"addChild"):
                self.assertNotIn(feature, dll)
            for slot in (b"Positive", b"Negative", b"Neutral", b"Question"):
                self.assertIn(b"root.Menu_mc.FadeHolder_mc." + slot +
                              b".Holder.Button_mc.textField_tf.wordWrap\0", dll)
