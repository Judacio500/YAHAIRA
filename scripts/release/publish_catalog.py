"""Publish each trusted installed package; reruns skip identical published metadata."""
import json
import os
import subprocess
import sys
from pathlib import Path
import psycopg
from pymongo import MongoClient
from uuid import UUID

ROOT = Path(os.environ.get("YAH_PACKAGES_ROOT", "/packages"))
SCRIPT = Path(__file__).with_name("publish_game.py")

def canonical(obj):
    return json.dumps(obj, sort_keys=True, separators=(",", ":"), allow_nan=False)

def main():
    manifests = sorted(ROOT.glob("*/*/manifest.json"))
    if not manifests:
        print("CATALOG_EMPTY: no games installed")
        return
    for path in manifests:
        m = json.loads(path.read_text(encoding="utf-8"))
        game, version, world = UUID(m["game_id"]), m["game_version"], UUID(m["world_id"])
        if path.parent != ROOT / str(game) / version or game.version != 4 or world.version != 4:
            raise ValueError("Manifest location mismatch")
        scene_path = path.with_name("scene.json")
        scene = json.loads(scene_path.read_text(encoding="utf-8"))
        # Always recheck client hash and server path using the same public validator,
        # including already-published entries (before skipping).
        from publish_game import relative_entry
        import hashlib
        base = path.parent.resolve()
        client = relative_entry(base, m["client_entry"])
        server = relative_entry(base, "server/game_server")
        assets = relative_entry(base, m["assets_dir"])
        if not client.is_file() or not server.is_file() or not os.access(server, os.X_OK) or not assets.is_dir():
            raise ValueError("Missing/non-executable package binary or assets")
        with client.open("rb") as f:
            if hashlib.file_digest(f, "sha256").hexdigest() != m["client_sha256"]:
                raise ValueError("Client hash mismatch")
        with psycopg.connect(os.environ["YAH_PG_ADMIN_DSN"], connect_timeout=5) as sql:
            row = sql.execute("SELECT status,world_id,manifest FROM game_versions WHERE game_id=%s AND game_version=%s",(game,version)).fetchone()
        args = [sys.executable,str(SCRIPT),str(path),str(scene_path),"--packages",str(ROOT),"--server-platform","linux"]
        if row and row[0] == "published":
            with MongoClient(os.environ["YAH_MONGO_ADMIN_URI"], serverSelectionTimeoutMS=5000) as mongo:
                w = mongo.yah_platform.worlds.find_one({"_id":str(world),"game_id":str(game),"game_version":version})
            if row[1] != world or canonical(row[2]) != canonical(m) or not w or canonical(w["scene"]) != canonical(scene):
                raise ValueError("Published version differs from supplied package")
            print(f"Already published: {game}/{version}")
            continue
        if row and row[0] == "draft": args.append("--existing-draft")
        elif row: raise ValueError("Cannot republish a retired version")
        subprocess.run(args, check=True)
    print("CATALOG_OK")

if __name__ == "__main__":
    try: main()
    except Exception as e:
        print("Catalog installation failed: " + type(e).__name__, file=sys.stderr)
        sys.exit(1)
