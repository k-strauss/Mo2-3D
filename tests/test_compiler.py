import json
import tempfile
import unittest
from pathlib import Path

from mo2_engine.compiler import (
    CompileError, compile_file, compile_source, execute_bytecode, load_bytecode,
)


class CompilerV2Tests(unittest.TestCase):
    def test_compile_to_structured_bytecode(self):
        artifact = compile_source(
            'score << 2;\n!double : {\n score << $score * 2;\n return $score;\n}\n'
            'resultat << double;\nif : $resultat==4 {\n square : px=1, py=2, x=10, y=10;\n}\n'
        )
        self.assertEqual(artifact["format"], "mo2-3d-bytecode")
        self.assertEqual(artifact["stats"]["functions"], 1)
        self.assertTrue(any(op["op"] == "BRANCH" for op in artifact["code"]))
        self.assertEqual(artifact["code"][0]["op"], "INSTRUCTION")

    def test_compile_rejects_call_before_definition(self):
        with self.assertRaises(CompileError) as error:
            compile_source("soigner;\n!soigner : {\n return 1;\n}\n")
        self.assertEqual(error.exception.line, 1)

    def test_compile_rejects_return_outside_function(self):
        with self.assertRaises(CompileError):
            compile_source("return 10;\n")

    def test_compile_rejects_break_outside_loop(self):
        with self.assertRaises(CompileError):
            compile_source("break;\n")

    def test_compile_file_and_vm_execution(self):
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "game.txt"
            output = Path(folder) / "game.mo2c"
            source.write_text("score << 3;\nscore << $score + 4;\n", encoding="utf-8")
            self.assertEqual(compile_file(source, output), output)
            artifact = load_bytecode(output)
            self.assertEqual(artifact["stats"]["instructions"], 2)
            result = execute_bytecode(output)
            self.assertEqual(result["variables"]["score"], 7)

    def test_vm_executes_functions_and_returns(self):
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "game.txt"
            output = Path(folder) / "game.mo2c"
            source.write_text(
                "score << 6;\\n!double : {\\n return $score * 2;\\n}\\n"
                "resultat << double;\\n",
                encoding="utf-8",
            )
            compile_file(source, output)
            result = execute_bytecode(output)
            self.assertEqual(result["variables"]["resultat"], 12)

    def test_compile_rejects_nested_function_definition(self):
        with self.assertRaises(CompileError):
            compile_source("if : true {\\n !inside : {\\n }\\n}\\n")

    def test_compile_rejects_function_assignment_before_definition(self):
        with self.assertRaises(CompileError):
            compile_source("resultat << double;\\n!double : {\\n return 2;\\n}\\n")

    def test_bytecode_integrity_check(self):
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "game.txt"
            output = Path(folder) / "game.mo2c"
            source.write_text("score << 5;\n", encoding="utf-8")
            compile_file(source, output)
            data = json.loads(output.read_text(encoding="utf-8"))
            data["source"] = "score << 99;"
            output.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "corrompu"):
                load_bytecode(output)


if __name__ == "__main__":
    unittest.main()
