"""Generate local TLS credentials; preserve all existing DB/TLS credentials."""
import os
import secrets
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
local = ROOT / "config/local-db"
paths = [local / n for n in ("compose.env", "server.env", "panel.env", "readonly.env")]
if not any(p.exists() for p in paths):
    subprocess.run([sys.executable, str(ROOT / "scripts/docker/create_db_env.py")], check=True)
if not all(p.is_file() for p in paths):
    raise SystemExit("Incomplete database credentials: restore existing files; do not regenerate.")
for name in ("private", "generated"):
    (ROOT / "config/tls" / name).mkdir(parents=True, exist_ok=True)
(ROOT / "packages").mkdir(exist_ok=True)
key = local / "tls.env"
private = ROOT / "config/tls/private/server.jks"
if not key.exists():
    if private.exists():
        raise SystemExit("Existing TLS keystore has no tls.env; restore its password.")
    with os.fdopen(os.open(key, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "w") as f:
        f.write("YAH_TLS_PASSWORD=" + secrets.token_hex(32) + "\n")
print("LOCAL_CONFIG_OK")

if "--host-tls" in sys.argv[1:]:
    # Developer-only shortcut: prepare public truststore while Docker images build.
    # The distribution itself uses the container-based initializer instead.
    env = dict(os.environ)
    env["YAH_TLS_PASSWORD"] = key.read_text(encoding="utf-8").strip().split("=", 1)[1]
    if not env["YAH_TLS_PASSWORD"] or not env["YAH_TLS_PASSWORD"].isalnum():
        raise SystemExit("Invalid TLS environment file; restore existing configuration.")
    public = ROOT / "config/tls/generated/truststore.jks"
    cert = public.with_name("server.cer")
    def keytool(*args):
        subprocess.run(["keytool", *map(str, args)], env=env, check=True)
    if not private.exists():
        keytool("-genkeypair", "-alias", "yah-local", "-keyalg", "RSA", "-keysize", "3072", "-validity", "365",
                "-dname", "CN=localhost", "-ext", "SAN=dns:localhost,ip:127.0.0.1", "-storetype", "JKS",
                "-keystore", private, "-storepass:env", "YAH_TLS_PASSWORD", "-keypass:env", "YAH_TLS_PASSWORD")
    keytool("-exportcert", "-alias", "yah-local", "-keystore", private, "-storetype", "JKS",
            "-storepass:env", "YAH_TLS_PASSWORD", "-file", cert)
    temp = public.with_name("truststore.tmp.jks")
    if temp.exists(): temp.unlink()
    keytool("-importcert", "-noprompt", "-alias", "yah-local", "-storetype", "JKS", "-file", cert,
            "-keystore", temp, "-storepass", "changeit")
    temp.replace(public)
    print("TLS_TRUSTSTORE_OK")
