import tempfile, unittest
from pathlib import Path
from tools.export_game import validate_inputs

class StandaloneExportValidationTests(unittest.TestCase):
    def test_accepts_txt(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"level.txt"; p.write_text("window;",encoding="utf-8")
            self.assertEqual(validate_inputs(p,"My_Game"),p.resolve())
    def test_rejects_missing(self):
        with tempfile.TemporaryDirectory() as d:
            with self.assertRaisesRegex(ValueError,"introuvable"): validate_inputs(Path(d)/"x.txt","Game")
    def test_rejects_extension(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"level.json"; p.write_text("{}",encoding="utf-8")
            with self.assertRaisesRegex(ValueError,"txt"): validate_inputs(p,"Game")
    def test_rejects_unsafe_names(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"x.txt"; p.write_text("",encoding="utf-8")
            for name in ("../escape","","a"*49,"bad name"):
                with self.subTest(name=name), self.assertRaises(ValueError): validate_inputs(p,name)
if __name__=="__main__": unittest.main()
