# YAH Platform 0.1.0 — local release

The server bundle builds Docker images from the included tracked sources. The Windows client is a jpackage application image. Games are a separate catalog archive. No Azure deployment is required. See `scripts/release/` for the commands.

Server (Windows PowerShell, Docker Desktop running):

    powershell -ExecutionPolicy Bypass -File scripts/release/start-local.ps1

Do not delete database volumes or regenerate credentials. The local server listens on loopback ports 5000/TCP, 5001/TCP, 5002/UDP; Streamlit on http://127.0.0.1:8501. Docker bridge multicast is not promised on the host.

Client: extract the client archive, place the public truststore from this server at `YAH-Client/config/truststore.jks`, and open `YAH-Client.exe`. Never distribute `server.jks`, `tls.env` or DB credential files. A fresh server generates a new certificate, so its matching public truststore must replace the one in the client artifact.

Catalog: install only trusted native games. The archive has `packages/<game-id>/<version>/{manifest.json,scene.json,client/,server/}`. Copy server and client sides using `scripts/release/install-catalog.ps1`, then publish from the server with the command in the integration guide. No rebuild is needed.
