import argparse, json, os, re, shutil, subprocess, sys, zipfile
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]

def validate_inputs(game_file, name):
    original = Path(game_file).expanduser()
    if original.is_symlink(): raise ValueError("Les liens symboliques ne sont pas acceptés.")
    source = original.resolve()
    if not source.is_file(): raise ValueError(f"Fichier de jeu introuvable : {source}")
    if source.suffix.lower() != ".txt": raise ValueError("Le fichier de jeu doit être un .txt Mo2-3D.")
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_-]{0,47}", name):
        raise ValueError("Nom invalide : 1 à 48 caractères alphanumériques, _ ou -.")
    return source

def export_game(game_file, name, output_dir):
    source = validate_inputs(game_file, name)
    output = Path(output_dir).expanduser().resolve()
    output.mkdir(parents=True, exist_ok=True)
    work, dist, spec = output/".mo2-build", output/".mo2-dist", output/".mo2-spec"
    archive_path = output / f"{name}-standalone-{sys.platform}.zip"
    for path in (work, dist, spec):
        if path.exists(): shutil.rmtree(path)
    if archive_path.exists(): archive_path.unlink()
    subprocess.run([sys.executable, "-m", "PyInstaller", "--noconfirm", "--clean",
        "--onedir", "--collect-all", "pygame", "--name", name,
        "--distpath", str(dist), "--workpath", str(work), "--specpath", str(spec),
        str(ROOT/"interpreteur.py")], cwd=ROOT, check=True)
    bundle = dist/name
    shutil.copy2(source, bundle/"mon_jeu.txt")
    (bundle/"LISEZ-MOI.txt").write_text(
        f"Jeu Mo2-3D : {name}\nLancez {name}{'.exe' if os.name == 'nt' else ''}.\n"
        "Python et Pygame sont embarqués. Le jeu est chargé depuis mon_jeu.txt.\n", encoding="utf-8")
    manifest = {"format":"mo2-3d-standalone","format_version":1,"game":name,
        "entrypoint":name+(".exe" if os.name=="nt" else ""),"game_file":"mon_jeu.txt",
        "platform":sys.platform,"python":sys.version.split()[0],"runtime":"PyInstaller onedir + Pygame"}
    (bundle/"mo2-standalone.json").write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
    with zipfile.ZipFile(archive_path,"w",compression=zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(bundle.rglob("*")):
            if path.is_file() and not path.is_symlink(): archive.write(path,Path(name)/path.relative_to(bundle))
    with zipfile.ZipFile(archive_path) as archive:
        bad=archive.testzip()
        if bad: raise RuntimeError(f"Archive ZIP invalide : {bad}")
    for path in (work,dist,spec): shutil.rmtree(path,ignore_errors=True)
    return archive_path

def main():
    parser=argparse.ArgumentParser(description="Exporter un jeu Mo2-3D en archive autonome.")
    parser.add_argument("game_file")
    parser.add_argument("--name",default="Mo2-Game")
    parser.add_argument("--output",default="builds/standalone")
    args=parser.parse_args()
    try: result=export_game(args.game_file,args.name,args.output)
    except (OSError,ValueError,subprocess.CalledProcessError,RuntimeError) as error: parser.error(str(error))
    print(f"Jeu autonome créé : {result}")
if __name__=="__main__": main()
