param([string]$ClientRoot = 'dist/YAH-Client')
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Set-Location $root
$ClientRoot = (Resolve-Path -LiteralPath $ClientRoot).Path
foreach($f in Get-ChildItem -Path packages -Recurse -File -Filter manifest.json) {
    $m = Get-Content -LiteralPath $f.FullName -Raw | ConvertFrom-Json
    $id = [string]$m.game_id; $v = [string]$m.game_version
    if($id -cnotmatch '^[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$' -or $v -cnotmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$') { throw 'Invalid game identifier or version' }
    $source = Join-Path $f.Directory.FullName 'client'
    if((Get-FileHash -LiteralPath (Join-Path $source 'game_client.exe') -Algorithm SHA256).Hash.ToLowerInvariant() -cne $m.client_sha256) { throw 'Client hash mismatch' }
    $dest = Join-Path $ClientRoot "packages/$id/$v"
    if(Test-Path $dest) { throw "Package already exists: $id/$v" }
    New-Item -ItemType Directory -Force $dest | Out-Null
    Copy-Item -LiteralPath $source -Destination $dest -Recurse
}
Write-Host 'CLIENT_CATALOG_OK'
