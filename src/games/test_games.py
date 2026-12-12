"""Exercise the game processes over the same NDJSON boundaries as Java."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
import hashlib
import itertools
import json
import os
from pathlib import Path
from queue import Empty, Queue
import re
import shutil
import subprocess
import tempfile
from threading import Thread
from time import monotonic
from uuid import UUID

from stage import GAMES, ROOT

ROOM = "c49de3b9-54b9-40e8-97dd-251d927da06f"
PLAYERS = [f"00000000-0000-4000-8000-{i:012x}" for i in range(1, 6)]
SUFFIX = ".exe" if os.name == "nt" else ""


def hashed(key):
    value = 2166136261
    for byte in key.encode():
        value = ((value ^ byte) * 16777619) & 0xffffffff
    return value


def decoded(node):
    if node["type"] == "dict":
        return {field["key"]: decoded(field) for field in node["value"]}
    if node["type"] == "array":
        return [decoded(field) for field in node["value"]]
    return node["value"]


def match(snapshot):
    state = decoded(snapshot["world"])[hashed("match")]
    return lambda key: state.get(hashed(key))


class Process:
    def __init__(self, binary, directory):
        self.frames = Queue()
        self.serial = itertools.count(1)
        self.logs = tempfile.TemporaryFile()
        self.child = subprocess.Popen([str(binary.resolve())], cwd=directory, stdin=subprocess.PIPE,
                                      stdout=subprocess.PIPE, stderr=self.logs, text=True, encoding="utf-8")
        Thread(target=self.read, daemon=True).start()

    def read(self):
        try:
            for line in self.child.stdout:
                self.frames.put(json.loads(line))
        except (ValueError, OSError) as error:
            self.frames.put(error)
        finally:
            self.frames.put(None)

    def send(self, kind, payload, correlated=False):
        message = dict(version=1, type=kind, payload=payload)
        if correlated:
            message["id"] = str(next(self.serial))
        self.child.stdin.write(json.dumps(message, ensure_ascii=False) + "\n")
        self.child.stdin.flush()
        return message.get("id")

    def receive(self, kind, predicate=lambda payload: True, timeout=5, request_id=None):
        deadline = monotonic() + timeout
        while True:
            try:
                item = self.frames.get(timeout=max(0, deadline - monotonic()))
            except Empty as error:
                raise AssertionError(f"Timed out waiting for {kind}") from error
            if not isinstance(item, dict):
                raise AssertionError(f"Invalid frame or child exited waiting for {kind}: {item}")
            if item["type"] == "error" and item["payload"].get("fatal"):
                raise AssertionError(item)
            if item["type"] == kind and (request_id is None or item.get("id") == request_id) and predicate(item["payload"]):
                return item["payload"]

    def request(self, kind, reply, **payload):
        return self.receive(reply, request_id=self.send(kind, payload, True))

    def snapshot(self, predicate, timeout=5):
        return self.receive("snapshot", lambda payload: predicate(match(payload)), timeout=timeout)

    def player_input(self, player, seq, mode="state", **controls):
        self.send("input", dict(player_id=player, input_seq=seq, mode=mode, controls=controls))

    def close(self):
        self.request("shutdown", "bye")
        assert self.child.wait(timeout=5) == 0


@contextmanager
def process(binary, workdir):
    proc = Process(binary, workdir)
    try:
        yield proc
        proc.close()
    except Exception as error:
        proc.logs.seek(0)
        raise AssertionError(f"{binary.name}: {error}\n{proc.logs.read().decode(errors='replace')}") from error
    finally:
        if proc.child.poll() is None:
            proc.child.kill()
        proc.child.wait(timeout=5)
        proc.child.stdin.close()
        proc.child.stdout.close()
        proc.logs.close()


def game_info(slug):
    manifest = json.loads((ROOT / slug / "game.json").read_text())
    scene = json.loads((ROOT / slug / "scene.json").read_text())
    return manifest, scene


@contextmanager
def server(slug, packages=None):
    spec, scene = game_info(slug)
    with tempfile.TemporaryDirectory() as temp:
        if packages is None:
            location = Path(temp)
            binary = ROOT / "build" / f"{slug}-server{SUFFIX}"
            if slug == "escape":
                shutil.copytree(ROOT / slug / "assets" / "Configuracion", location / "server/assets/Configuracion")
        else:
            location = packages / spec["game_id"] / spec["game_version"]
            binary = location / "server" / f"game_server{SUFFIX}"
        with process(binary, location) as session:
            fields = {name: spec[name] for name in ("game_id", "game_version", "world_id", "tick_rate", "snapshot_rate")}
            session.request("init", "ready", room_id=ROOM, scene=scene, **fields)
            yield session


def start(session, seats):
    for player in PLAYERS[:seats]:
        session.request("player_join", "player_joined", player_id=player)
    return session.snapshot(lambda state: state("phase") == 2, timeout=9)


def pong():
    with server("pong") as p:
        snap = start(p, 2)
        initial = match(snap)("court")
        rejected = p.request("player_join", "error", player_id=PLAYERS[2])
        assert not rejected["fatal"]
        p.player_input(PLAYERS[0], 1, move_x=0, move_y=1)
        p.player_input(PLAYERS[1], 1, move_x=0, move_y=-1)
        p.snapshot(lambda s: s("court")[2] > initial[2] + .45 and s("court")[3] < initial[3] - .45)
        p.snapshot(lambda s: s("score_0") + s("score_1") > 0, timeout=8)
        p.request("player_leave", "player_left", player_id=PLAYERS[1])
        result = p.receive("game_over", timeout=8)
        assert [row["player_id"] for row in result["results"]] == [PLAYERS[0]]


def snake_head(state, slot):
    body = state(f"snake_{slot}")
    return body[1] & 255 if body else None


def snake():
    with server("snake") as p:
        start(p, 4)
        p.player_input(PLAYERS[0], 0, "event", move_x=0, move_y=-1)
        p.player_input(PLAYERS[1], 0, "event", move_x=0, move_y=1)
        p.snapshot(lambda s: snake_head(s, 0) is not None and snake_head(s, 0) // 18 > 2 and
                   snake_head(s, 1) is not None and snake_head(s, 1) // 18 < 9)
        # Keep moving until the walls eliminate the snakes. One result per entrant.
        p.receive("game_event", lambda data: data["name"] == "match_finished", timeout=9)
        result = p.receive("game_over", timeout=8)
        assert {r["player_id"] for r in result["results"]} == set(PLAYERS[:4])


def maze():
    layout = re.findall(r'^    "([#1234ABCG.]+)"[,\n]', (ROOT / "maze/rules.h").read_text(), re.M)
    assert len(layout) == 11
    reachable, pending = set(), [(1, 1)]
    while pending:
        x, y = pending.pop()
        if (x, y) in reachable or layout[y][x] == "#":
            continue
        reachable.add((x, y))
        pending.extend(((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)))
    assert set("1234ABCG") <= {layout[y][x] for x, y in reachable}
    with server("maze") as p:
        start(p, 4)
        for player, direction in ((PLAYERS[0], 1), (PLAYERS[1], -1)):
            p.player_input(player, 1, move_x=direction, move_y=0)
        p.snapshot(lambda s: s("racer_0")[0] > 2 and s("racer_1")[0] < 13)
        # Absolute state expires. A player cannot keep moving on a lost key-up frame.
        snap = p.snapshot(lambda s: s("racer_0")[0] > 2.8)
        fixed_x = p.receive("snapshot", lambda data: data["tick"] > snap["tick"] + 35)
        fixed_x2 = p.receive("snapshot", lambda data: data["tick"] > fixed_x["tick"] + 15)
        assert match(fixed_x)("racer_0")[0] == match(fixed_x2)("racer_0")[0]


def escape():
    with server("escape") as p:
        p.request("player_join", "player_joined", player_id=PLAYERS[0])
        assert not p.request("player_join", "error", player_id=PLAYERS[1])["fatal"]
        p.player_input(PLAYERS[0], 0, "event", action="level", level=0)
        snap = p.snapshot(lambda s: s("phase") == 1)
        assert match(snap)("maze_player")[0] == 10.5
        for seq in range(16):
            p.player_input(PLAYERS[0], seq, forward=1, lateral=0, turn=0, fire=0)
            try:
                info = p.receive("game_event", lambda data: data["name"] == "puzzle_opened", timeout=.25)
                break
            except AssertionError as error:
                if not isinstance(error.__cause__, Empty):
                    raise
        else:
            raise AssertionError("No authoritative puzzle event")
        data = info["data"]
        assert "correct" not in data and len(data["answers"]) == 3
        source = (ROOT / "escape/original/Escenarios/bancoAcertijos.c").read_text()
        answer = re.search(r'"' + re.escape(data["text"]) + r'",\{[^\n]+?\},([012])\}', source)
        assert answer
        p.player_input(PLAYERS[0], 1, "event", action="answer", question=data["question"] + 1,
                       option=int(answer[1]) + 1)
        p.snapshot(lambda s: s("question") == data["question"] and s("doors") == 0)
        p.player_input(PLAYERS[0], 2, "event", action="answer", question=data["question"], option=int(answer[1]) + 1)
        p.snapshot(lambda s: s("question") == 0 and s("doors") == 1)
        p.request("player_leave", "player_left", player_id=PLAYERS[0])


def view(slug, packages):
    spec, _ = game_info(slug)
    path = packages / spec["game_id"] / spec["game_version"]
    manifest = json.loads((path / "manifest.json").read_text())
    client = path / manifest["client_entry"]
    with client.open("rb") as stream:
        assert hashlib.file_digest(stream, "sha256").hexdigest() == manifest["client_sha256"]
    assert (path / manifest["assets_dir"]).is_dir()
    assert all(UUID(manifest[key]).version == 4 for key in ("game_id", "world_id"))
    with server(slug, packages) as backend:
        joined = backend.request("player_join", "player_joined", player_id=PLAYERS[0])["snapshot"]
        with process(client, path) as window:
            window.request("init_view", "view_ready", game_id=spec["game_id"], game_version=spec["game_version"],
                           player_id=PLAYERS[0], snapshot=joined)
            if slug == "escape":
                backend.player_input(PLAYERS[0], 0, "event", action="level", level=1)
                snapshot = backend.snapshot(lambda state: state("phase") == 1)
                assert match(snapshot)("level") == 1
            else:
                backend.request("player_join", "player_joined", player_id=PLAYERS[1])
                snapshot = backend.snapshot(lambda state: state("phase") == 2, timeout=9)
            window.send("snapshot", snapshot)
            if slug != "snake":
                assert window.receive("input")["mode"] == "state"
            assert window.child.poll() is None


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--views", type=Path, help="Verify installed client executables with a display")
    args = parser.parse_args()
    with ThreadPoolExecutor(max_workers=4) as executor:
        if args.views:
            tests = [(slug, executor.submit(view, slug, args.views.resolve())) for slug in GAMES]
        else:
            tests = [(test.__name__, executor.submit(test)) for test in (pong, snake, maze, escape)]
        for name, task in tests:
            task.result()
            print(f"OK {name}", flush=True)
