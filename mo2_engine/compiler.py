"""Compilateur Mo2-3D V2 : source -> bytecode JSON -> machine virtuelle.

Le compilateur conserve la grammaire Mo2-3D et réutilise le moteur d'exécution V1
pour les opérations de jeu déjà prises en charge.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path
from typing import Any

BYTECODE_FORMAT = "mo2-3d-bytecode"
BYTECODE_VERSION = 1


class CompileError(Exception):
    def __init__(self, line: int, message: str):
        super().__init__(f"Erreur ligne {line} : {message}")
        self.line = line
        self.message = message


def _engine():
    try:
        import interpreteur
    except ImportError as exc:
        raise RuntimeError("Impossible de charger le moteur Mo2-3D. Installe les dépendances du projet.") from exc
    return interpreteur


def _walk(nodes):
    for node in nodes:
        yield node
        if node.get("type") == "if":
            for _, body, _ in node.get("branches", []):
                yield from _walk(body)
        elif "corps" in node:
            yield from _walk(node["corps"])


def _validate_tree(nodes, engine):
    reserved = (set(engine.FONCTIONS_JEU) | set(engine.FONCTIONS_FORMES) |
                {"show", "if", "else", "while", "for", "repeat", "every",
                 "break", "continue", "return", "add", "remove", "random", "touch"})
    top_level_functions = {id(node) for node in nodes if node["type"] == "function_def"}
    for node in _walk(nodes):
        if node["type"] == "function_def" and id(node) not in top_level_functions:
            raise CompileError(node["ligne"], "une fonction d'appel doit être définie au niveau principal.")
    definitions = {}
    variable_names = set(engine.MEMOIRE_INITIALE)
    for node in _walk(nodes):
        if node["type"] == "function_def":
            name = node["nom"]
            if name in definitions:
                raise CompileError(node["ligne"], f"la fonction {name} existe déjà (ligne {definitions[name]}).")
            if name in reserved:
                raise CompileError(node["ligne"], f"le nom {name} est réservé par le moteur.")
            definitions[name] = node["ligne"]
        elif node["type"] == "instruction":
            import re
            match = re.match(r"^\s*([A-Za-z_][A-Za-z0-9_]*)\s*<<", node["texte"])
            if match:
                variable_names.add(match.group(1))

    for node in nodes:
        if node["type"] == "function_def" and node["nom"] in variable_names:
            raise CompileError(node["ligne"], f"le nom {node['nom']} est déjà utilisé par une variable.")

    def check(body, *, function=False, loop=False):
        for node in body:
            kind, line = node["type"], node["ligne"]
            if kind == "return" and not function:
                raise CompileError(line, "return utilisé en dehors d'une fonction d'appel.")
            if kind in ("break", "continue") and not loop:
                raise CompileError(line, f"{kind} utilisé en dehors d'une boucle.")
            if kind == "call":
                definition_line = definitions.get(node["nom"])
                if definition_line is None or definition_line > line:
                    raise CompileError(line, f"la fonction d'appel {node['nom']} n'existe pas encore.")
            if kind == "instruction":
                import re
                assignment_call = re.fullmatch(
                    r"\s*[A-Za-z_][A-Za-z0-9_]*\s*<<\s*([A-Za-z_][A-Za-z0-9_]*)\s*;",
                    node["texte"],
                )
                if assignment_call and assignment_call.group(1) in definitions:
                    definition_line = definitions[assignment_call.group(1)]
                    if definition_line > line:
                        raise CompileError(line, f"la fonction d'appel {assignment_call.group(1)} n'existe pas encore.")
            if kind == "if":
                for _, branch, _ in node["branches"]:
                    check(branch, function=function, loop=loop)
            elif kind in ("while", "for", "repeat"):
                check(node["corps"], function=function, loop=True)
            elif kind == "every":
                check(node["corps"], function=function, loop=loop)
            elif kind == "function_def":
                if function:
                    raise CompileError(line, "une fonction d'appel ne peut pas être définie à l'intérieur d'un autre bloc.")
                check(node["corps"], function=True, loop=False)

    check(nodes)
    return definitions


def _emit(nodes):
    """Produit un bytecode structuré, chaque opération conservant sa ligne source."""
    code = []
    for node in nodes:
        kind = node["type"]
        if kind == "function_def":
            continue
        if kind == "if":
            code.append({"op": "BRANCH", "line": node["ligne"],
                         "branches": [{"condition": cond, "line": line, "code": _emit(body)}
                                      for cond, body, line in node["branches"]]})
        elif kind in ("while", "for", "repeat", "every"):
            code.append({"op": kind.upper(), "line": node["ligne"],
                         "properties": node["procedes"], "code": _emit(node["corps"])})
        elif kind == "instruction":
            code.append({"op": "INSTRUCTION", "line": node["ligne"], "source": node["texte"]})
        elif kind == "show":
            code.append({"op": "SHOW", "line": node["ligne"], "source": node["texte"]})
        elif kind == "call":
            code.append({"op": "CALL", "line": node["ligne"], "name": node["nom"]})
        elif kind == "return":
            code.append({"op": "RETURN", "line": node["ligne"], "expression": node.get("expression")})
        elif kind in ("break", "continue"):
            code.append({"op": kind.upper(), "line": node["ligne"]})
        else:
            raise CompileError(node.get("ligne", 1), f"instruction interne non reconnue : {kind}")
    return code


def _node_to_bytecode(node):
    kind = node["type"]
    if kind == "function_def":
        return {"op": "FUNCTION", "line": node["ligne"], "name": node["nom"],
                "code": _emit(node["corps"])}
    return _emit([node])[0]


def compile_source(source: str, *, source_name: str = "mon_jeu.txt",
                   base_dir: str | Path = ".") -> dict[str, Any]:
    if not isinstance(source, str):
        raise TypeError("Le code source doit être du texte.")
    engine = _engine()
    engine.MEMOIRE_INITIALE = {"score": 0, "life": 3, "timer": 60}
    try:
        tree = engine.analyser_structure(source)
        definitions = _validate_tree(tree, engine)
    except engine.ErreurMo2D as exc:
        raise CompileError(exc.ligne, exc.explication) from exc

    functions = [node for node in tree if node["type"] == "function_def"]
    program = [node for node in tree if node["type"] != "function_def"]
    # The complete source is embedded so compiled files remain portable.
    return {
        "format": BYTECODE_FORMAT,
        "bytecode_version": BYTECODE_VERSION,
        "language_version": "V2",
        "source_name": Path(source_name).name,
        "source_sha256": hashlib.sha256(source.encode("utf-8")).hexdigest(),
        "base_dir": str(Path(base_dir).resolve()),
        "functions": [_node_to_bytecode(node) for node in functions],
        "code": _emit(program),
        "source": source,
        "stats": {"functions": len(functions), "instructions": sum(1 for _ in _walk(program)),
                  "lines": len(source.splitlines())},
    }


def compile_file(source_path: str | Path, output_path: str | Path | None = None) -> Path:
    source_file = Path(source_path).resolve()
    if not source_file.is_file():
        raise FileNotFoundError(f"Fichier source introuvable : {source_file}")
    source = source_file.read_text(encoding="utf-8-sig")
    artifact = compile_source(source, source_name=source_file.name, base_dir=source_file.parent)
    destination = Path(output_path) if output_path else source_file.with_suffix(".mo2c")
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(json.dumps(artifact, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    return destination


def _restore_nodes(code):
    """Reconstruit l'AST V1 depuis les opcodes, pour partager le runtime existant."""
    result = []
    reverse = {"INSTRUCTION": "instruction", "SHOW": "show", "CALL": "call",
               "RETURN": "return", "BREAK": "break", "CONTINUE": "continue"}
    for op in code:
        line = int(op["line"])
        if op["op"] == "BRANCH":
            branches = []
            for branch in op["branches"]:
                branches.append((branch.get("condition"), _restore_nodes(branch["code"]),
                                 int(branch["line"])))
            result.append({"type": "if", "branches": branches, "ligne": line})
        elif op["op"] in ("WHILE", "FOR", "REPEAT", "EVERY"):
            result.append({"type": op["op"].lower(), "procedes": op["properties"],
                           "corps": _restore_nodes(op["code"]), "ligne": line})
        elif op["op"] in reverse:
            kind = reverse[op["op"]]
            node = {"type": kind, "ligne": line}
            if kind in ("instruction", "show"):
                node["texte"] = op["source"]
            elif kind == "call":
                node["nom"] = op["name"]
            elif kind == "return":
                node["expression"] = op.get("expression")
            result.append(node)
        else:
            raise ValueError(f"Opcode inconnu : {op['op']}")
    return result


def load_bytecode(path: str | Path) -> dict[str, Any]:
    artifact_path = Path(path)
    artifact = json.loads(artifact_path.read_text(encoding="utf-8"))
    if artifact.get("format") != BYTECODE_FORMAT:
        raise ValueError("Ce fichier n'est pas un bytecode Mo2-3D.")
    if artifact.get("bytecode_version") != BYTECODE_VERSION:
        raise ValueError("Version de bytecode incompatible.")
    digest = hashlib.sha256(artifact.get("source", "").encode("utf-8")).hexdigest()
    if digest != artifact.get("source_sha256"):
        raise ValueError("Le code source intégré au bytecode est corrompu.")
    return artifact


def execute_bytecode(path: str | Path) -> dict[str, Any]:
    """Exécute le bytecode avec le runtime Mo2-3D existant (sans ouvrir de fenêtre)."""
    artifact = load_bytecode(path)
    engine = _engine()
    engine.MEMOIRE_INITIALE = {"score": 0, "life": 3, "timer": 60}
    engine.FONCTIONS_APPEL = {}
    engine.APPELS_FONCTIONS_EN_COURS = 0
    engine.IMPORTS_RESSOURCES = {}
    engine.DOSSIER_JEU_ACTUEL = artifact.get("base_dir", str(Path(path).resolve().parent))
    functions = {}
    for item in artifact.get("functions", []):
        functions[item["name"]] = {"corps": _restore_nodes(item["code"]), "ligne": int(item["line"])}
    engine.FONCTIONS_APPEL = functions
    memory = dict(engine.MEMOIRE_INITIALE)
    objects, commands, names = [], [], {}
    code = _restore_nodes(artifact.get("code", []))
    engine._executer_noeuds(code, objects, commands, memory, names)
    return {"objects": objects, "commands": commands, "variables": memory,
            "stats": artifact.get("stats", {})}


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description="Compilateur Mo2-3D V2")
    parser.add_argument("source", help="Fichier source .txt Mo2-3D")
    parser.add_argument("-o", "--output", help="Chemin du bytecode .mo2c")
    parser.add_argument("--run", action="store_true", help="Exécuter le bytecode après compilation")
    args = parser.parse_args(argv)
    try:
        output = compile_file(args.source, args.output)
        artifact = load_bytecode(output)
        print(f"Compilation réussie : {output}")
        print(f"Fonctions : {artifact['stats']['functions']} | Instructions : {artifact['stats']['instructions']}")
        if args.run:
            result = execute_bytecode(output)
            print(f"Exécution terminée : {len(result['objects'])} objets, "
                  f"{len(result['commands'])} commandes, {len(result['variables'])} variables.")
        return 0
    except CompileError as exc:
        print(str(exc), file=sys.stderr)
        return 1
    except (OSError, ValueError, RuntimeError) as exc:
        print(f"Erreur compilateur : {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
