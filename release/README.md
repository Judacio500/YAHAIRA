# YAH Platform 0.1.0 — local release

The [v0.1.0 pre-release](https://github.com/Judacio500/YAHAIRA/releases/tag/v0.1.0) includes three archives: the Docker server bundle, the Windows x64 client and the game catalog. No Azure deployment is required.

## 1. Start the server

Extract `YAH-Server-Docker.zip` to a directory of your choice. Open PowerShell in the extracted server root (the directory containing `compose.db.yaml`, `compose.release.yaml` and `scripts/`). Start Docker Desktop.

```powershell
powershell -ExecutionPolicy Bypass -File scripts/release/start-local.ps1
```

The script generates local configuration, builds containers and starts the PostgreSQL, MongoDB, server and admin services. Allow the first build to complete. Use the following command from the server root to check status:

```powershell
docker compose --env-file config/local-db/compose.env --env-file config/local-db/tls.env -f compose.db.yaml -f compose.release.yaml ps
```

The local server listens on loopback ports 5000/TCP, 5001/TCP, 5002/UDP; Streamlit on http://127.0.0.1:8501. Docker bridge multicast is not promised on the host. Do not delete database volumes or regenerate credentials unless intentionally resetting the local instance.

## 2. Prepare the client

Extract `YAH-Client-Windows-x64.zip`. Copy the **public** truststore from the server's `config/tls/generated/truststore.jks` to `config/truststore.jks` under the client application directory (the directory containing `YAH-Client.exe`). Create the client `config` folder if needed.

Never distribute `server.jks`, `tls.env` or database credential files. A fresh server generates a new certificate, so its matching public truststore must replace the one in the client artifact.

## 3. Install and publish the game catalog

Keep `YAH-Catalog.zip` as an archive. From the server root, substitute the actual paths to the downloaded catalog and extracted client:

```powershell
.\scripts\release\install-catalog.ps1 -CatalogZip "C:\path\YAH-Catalog.zip" -ServerRoot (Get-Location).Path -ClientRoot "C:\path\YAH-Client"
docker compose --env-file config/local-db/compose.env --env-file config/local-db/tls.env -f compose.db.yaml -f compose.release.yaml exec -T admin python /opt/yah/publish_catalog.py
```

The installer verifies the catalog layout and client binary hashes, then copies appropriate files to the server and client package directories. The publisher registers the game metadata and worlds. Look for `CATALOG_FILES_OK` and `CATALOG_OK`. Install only trusted native games; do not overwrite published versions.

## 4. Launch

Open `YAH-Client.exe`, connect to the local server, select a game, and create or join a room. The administration UI is available at http://127.0.0.1:8501.

To stop the containers without deleting data, run:

```powershell
docker compose --env-file config/local-db/compose.env --env-file config/local-db/tls.env -f compose.db.yaml -f compose.release.yaml stop
```
