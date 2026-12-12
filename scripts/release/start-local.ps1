$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Set-Location $root
function Invoke-Checked { param([scriptblock]$Command) & $Command; if($LASTEXITCODE -ne 0) { throw "Command failed ($LASTEXITCODE)" } }
# Use Docker Python so no Python installation is required in the server distribution.
Invoke-Checked { docker run --rm --mount "type=bind,source=$root,target=/work" -w /work python:3.12-slim python scripts/release/init_local.py }
$compose = @('compose','--env-file','config/local-db/compose.env','--env-file','config/local-db/tls.env','-f','compose.db.yaml','-f','compose.release.yaml')
Invoke-Checked { docker @compose build server admin }
Invoke-Checked { docker @compose up -d --no-build postgres mongo }
# Wait for initialized databases and reapply the idempotent role migration on existing volumes.
Invoke-Checked { docker @compose up -d --wait --wait-timeout 180 postgres mongo }
Get-Content -Raw scripts/postgresql/02_roles.sql | docker @compose exec -T postgres sh -c 'PGPASSWORD="$POSTGRES_PASSWORD" psql -h 127.0.0.1 -U postgres -d yah_platform -v ON_ERROR_STOP=1'
if($LASTEXITCODE -ne 0) { throw 'Database role migration failed' }
Invoke-Checked { docker @compose up -d --no-build server admin }
Invoke-Checked { docker @compose ps -a }
Write-Host 'Admin: http://127.0.0.1:8501; client TLS trust: config/tls/generated/truststore.jks'
Write-Host 'Use docker compose logs server to confirm server startup before connecting.'
