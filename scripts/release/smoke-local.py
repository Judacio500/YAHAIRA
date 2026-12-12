"""Non-mutating local connectivity checks; not a multiplayer end-to-end test."""
import json
import socket
import ssl
from pathlib import Path

root = Path(__file__).resolve().parents[2]

def request(sock, kind, response):
    message = {"version": 1, "type": kind, "id": "release-smoke", "payload": {}}
    sock.sendall(json.dumps(message).encode() + b"\n")
    with sock.makefile("rb") as stream:
        line = stream.readline(1048577)
    data = json.loads(line)
    if data.get("version") != 1 or data.get("id") != "release-smoke" or data.get("type") != response:
        raise RuntimeError("Unexpected response to " + kind)
    return data["payload"]

with socket.create_connection(("127.0.0.1", 5001), timeout=5) as s:
    request(s, "ping", "pong")
print("TCP_OK")
with socket.create_connection(("127.0.0.1", 5001), timeout=5) as s:
    catalog = request(s, "catalog_list", "catalog")
    print("CATALOG_GAMES", len(catalog["games"]))
context = ssl.create_default_context(cadata=ssl.DER_cert_to_PEM_cert((root / "config/tls/generated/server.cer").read_bytes()))
context.minimum_version = ssl.TLSVersion.TLSv1_3
with socket.create_connection(("127.0.0.1", 5000), timeout=5) as s:
    with context.wrap_socket(s, server_hostname="127.0.0.1") as secure:
        request(secure, "ping", "pong")
print("TLS_OK")
with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
    s.settimeout(5)
    s.connect(("127.0.0.1", 5002))
    s.send(b"DIAG_PING_V1")
    if s.recv(1200) != b"DIAG_PONG_V1": raise RuntimeError("Unexpected UDP diagnostic reply")
print("UDP_DIAGNOSTIC_OK")
print("LOCAL_NETWORK_SMOKE_OK")
