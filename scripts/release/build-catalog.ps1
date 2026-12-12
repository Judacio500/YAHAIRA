$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Set-Location $root
$manifests = @(Get-ChildItem -Path packages -Recurse -File -Filter manifest.json)
if(-not $manifests.Count) { throw 'No games have been built. Catalog is intentionally separate.' }
$zip = Join-Path $root 'dist/YAH-Catalog.zip'
if(Test-Path $zip) { throw 'Catalog ZIP already exists; move it aside.' }
New-Item -ItemType Directory -Force dist | Out-Null
$staging = Join-Path ([IO.Path]::GetTempPath()) ('yah-catalog-' + [guid]::NewGuid())
try {
    foreach($mfile in $manifests) {
        $m = Get-Content -LiteralPath $mfile.FullName -Raw | ConvertFrom-Json
        $id = [string]$m.game_id; $v = [string]$m.game_version
        if($id -cnotmatch '^[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$' -or $v -cnotmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$') { throw 'Invalid game identifier or version' }
        if($mfile.Directory.FullName -ne ([IO.Path]::GetFullPath((Join-Path $root "packages/$id/$v")))) { throw 'Manifest location mismatch' }
        if($m.client_entry -ne 'client/game_client.exe' -or $m.assets_dir -ne 'client/assets') { throw 'Expected standard game package layout' }
        if((Get-FileHash -LiteralPath (Join-Path $mfile.Directory.FullName 'client/game_client.exe') -Algorithm SHA256).Hash.ToLowerInvariant() -cne $m.client_sha256) { throw 'Client hash mismatch' }
        $out = Join-Path $staging "packages/$id/$v"
        New-Item -ItemType Directory -Force $out,(Join-Path $out 'server') | Out-Null
        Copy-Item -LiteralPath $mfile.FullName,(Join-Path $mfile.Directory.FullName 'scene.json') -Destination $out
        Copy-Item -LiteralPath (Join-Path $mfile.Directory.FullName 'client') -Destination $out -Recurse
        Copy-Item -Path (Join-Path $mfile.Directory.FullName 'server/*') -Destination (Join-Path $out 'server') -Recurse
        if(-not (Test-Path (Join-Path $out 'server/game_server') -PathType Leaf)) { throw 'Missing Linux server binary' }
        if(-not (Test-Path (Join-Path $out 'client/assets') -PathType Container)) { throw 'Missing client assets' }
        # Preserve empty asset directories in the ZIP.
        if(-not (Get-ChildItem -LiteralPath (Join-Path $out 'client/assets') -Force)) { Set-Content -Path (Join-Path $out 'client/assets/README.txt') -Value 'No external assets.' }
    }
    Compress-Archive -Path (Join-Path $staging 'packages') -DestinationPath $zip
    Write-Host "CATALOG_BUILD_OK: $zip"
} finally { if(Test-Path $staging) { Remove-Item -LiteralPath $staging -Recurse -Force } }
