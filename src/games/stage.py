"""Install locally compiled games under the platform's C06 package root."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import tempfile

ROOT = Path(__file__).resolve().parent
GAMES = ("pong", "snake", "maze", "escape")


def stage(game, packages):
    suffix = ".exe" if os.name == "nt" else ""
    source = ROOT / game
    manifest = json.loads((source / "game.json").read_text(encoding="utf-8"))
    directory = packages / manifest["game_id"]
    directory.mkdir(parents=True, exist_ok=True)
    target = directory / manifest["game_version"]
    with tempfile.TemporaryDirectory(dir=directory) as temp:
        staged = Path(temp) / "package"
        client = staged / "client"
        server = staged / "server"
        server.mkdir(parents=True)
        (client / "assets").mkdir(parents=True)
        client_file = client / f"game_client{suffix}"
        shutil.copy2(ROOT / "build" / f"{game}-view{suffix}", client_file)
        shutil.copy2(ROOT / "build" / f"{game}-server{suffix}", server / f"game_server{suffix}")
        if game == "escape":
            shutil.copytree(source / "assets" / "Modelos", client / "assets" / "Modelos")
            shutil.copytree(source / "assets" / "Configuracion", server / "assets" / "Configuracion")
        manifest["client_entry"] = f"client/{client_file.name}"
        manifest["assets_dir"] = "client/assets"
        with client_file.open("rb") as stream:
            manifest["client_sha256"] = hashlib.file_digest(stream, "sha256").hexdigest()
        (staged / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
        shutil.copy2(source / "scene.json", staged / "scene.json")
        if target.exists():
            # Never replace a published version or a package built on another OS by accident.
            if not target.is_dir() or files_in(target) != files_in(staged):
                raise FileExistsError(f"Package already exists with different files: {target}")
        else:
            staged.rename(target)
    print(f"{game}  {target}")


def files_in(root):
    result = {}
    for item in root.rglob("*"):
        if item.is_file():
            with item.open("rb") as stream:
                result[item.relative_to(root)] = hashlib.file_digest(stream, "sha256").digest()
        elif item.is_dir():
            result[item.relative_to(root)] = None
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--packages", type=Path, required=True)
    parser.add_argument("games", nargs="*", metavar="GAME", help="pong, snake, maze, escape (default: all)")
    args = parser.parse_args()
    for game in args.games or GAMES:
        if game not in GAMES:
            parser.error(f"Unknown game: {game}")
        stage(game, args.packages)
