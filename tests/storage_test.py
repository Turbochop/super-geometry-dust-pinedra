"""Run with python tests/storage_test.py from a source checkout."""

import hashlib
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "release"))
import storage


class Storage(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.card = Path(folder.name).resolve()
        self.game = self.card / "games/pinedra" / storage.TITLE
        self.game.mkdir(parents=True)
        self.exe = self.game / storage.PROGRAM
        self.exe.write_bytes(b"test game")
        self.saved = self.game / "highScores.txt"
        self.saved.write_bytes(b"player")
        env = patch.dict(os.environ, {"SGD_DATA": "", "SGD_FAT": str(self.card)})
        env.start()
        self.addCleanup(env.stop)
        known = patch.object(storage, "BUILDS", {hashlib.sha256(b"test game").hexdigest()})
        known.start()
        self.addCleanup(known.stop)

    def test_drives(self):
        self.assertEqual(storage.game_path(self.card), self.game)
        usb = self.card / "usb0" / self.game.relative_to(self.card)
        os.environ["SGD_DATA"] = str(usb)
        self.assertEqual(storage.game_path(self.card), usb)
        for path in (self.card / "games", self.card / "pinedra", self.card.parent / storage.TITLE):
            os.environ["SGD_DATA"] = str(path)
            with self.assertRaises(ValueError):
                storage.game_path(self.card)

    def test_uninstall(self):
        other = self.game / "user.wav"
        other.touch()
        script = self.game / "run.sh"
        script.touch()
        for name in storage.MENU:
            path = self.card / name
            path.parent.mkdir(parents=True)
            path.write_bytes(b"custom")
        for _ in range(2):
            storage.uninstall(self.card, self.game)
        self.assertFalse(script.exists())
        self.assertFalse(self.exe.exists())
        self.assertTrue(other.exists())
        self.assertEqual(self.saved.read_bytes(), b"player")
        for name in storage.MENU:
            self.assertEqual((self.card / name).read_bytes(), b"custom")

    def test_refuse_unknown(self):
        self.exe.write_bytes(b"unknown")
        with self.assertRaises(ValueError):
            storage.uninstall(self.card, self.game)
        self.assertEqual(self.exe.read_bytes(), b"unknown")

    def test_rollback(self):
        script = self.game / "run.sh"
        script.touch()
        rename = Path.rename

        def fail_once(src, dst):
            if src == self.exe:
                raise OSError("test interruption")
            return rename(src, dst)

        with patch.object(Path, "rename", fail_once), self.assertRaises(OSError):
            storage.uninstall(self.card, self.game)
        self.assertTrue(script.is_file())
        self.assertTrue(self.exe.is_file())
        self.assertTrue(self.saved.is_file())


if __name__ == "__main__":
    unittest.main()
