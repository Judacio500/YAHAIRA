"""Build the manifest for the existing SDK demo after real binaries have been built."""
from pathlib import Path
import hashlib
import json
import shutil

ROOT = Path(__file__).resolve().parents[2]
GAME = "6901acb9-2343-4ad2-9e9a-732c868cd414"
WORLD = "f741b378-8197-4b35-81c7-35fc63435bd1"
PACKAGE = ROOT / "packages" / GAME / "1.0.0"
client = PACKAGE / "client/game_client.exe"
server = PACKAGE / "server/game_server"
with client.open("rb") as f:
    if f.read(2) != b"MZ": raise SystemExit("Expected Windows PE client")
    f.seek(0)
    digest = hashlib.file_digest(f, "sha256").hexdigest()
with server.open("rb") as f:
    if f.read(4) != b"\x7fELF": raise SystemExit("Expected Linux ELF server")
manifest = {"game_id": GAME, "game_version": "1.0.0", "world_id": WORLD,
            "name": "YAH Multiplayer Demo", "engine_version": "YAHAIRA-MVP-fixed",
            "protocol_version": 1, "input_schema_version": 1, "max_players": 4,
            "tick_rate": 30, "snapshot_rate": 20, "client_entry": "client/game_client.exe",
            "assets_dir": "client/assets", "client_sha256": digest}
(PACKAGE / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
shutil.copyfile(ROOT / "data/samples/yah-demo-scene.json", PACKAGE / "scene.json")
print("DEMO_PACKAGE_OK", PACKAGE)
