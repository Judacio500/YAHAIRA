param([Parameter(Mandatory=$true)][string]$CatalogZip,
      [Parameter(Mandatory=$true)][string]$ServerRoot,
      [Parameter(Mandatory=$true)][string]$ClientRoot)
$ErrorActionPreference = 'Stop'
$ServerRoot = (Resolve-Path -LiteralPath $ServerRoot).Path
$ClientRoot = (Resolve-Path -LiteralPath $ClientRoot).Path
$CatalogZip = (Resolve-Path -LiteralPath $CatalogZip).Path
Add-Type -AssemblyName System.IO.Compression.FileSystem
$staging = Join-Path ([IO.Path]::GetTempPath()) ('yah-catalog-' + [guid]::NewGuid())
New-Item -ItemType Directory $staging | Out-Null
try {
    $archive = [IO.Compression.ZipFile]::OpenRead($CatalogZip)
    try {
        foreach($e in $archive.Entries) {
            $name = $e.FullName.Replace('\','/')
            if($name -notmatch '^packages/' -or $name.Contains(':') -or ($name.Split('/') -contains '..')) { throw 'Unexpected catalog ZIP entry' }
            $target = [IO.Path]::GetFullPath((Join-Path $staging $name))
            if(-not $target.StartsWith($staging + [IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) { throw 'Unsafe catalog path' }
        }
    } finally { $archive.Dispose() }
    Expand-Archive -LiteralPath $CatalogZip -DestinationPath $staging
    $pkgs = Join-Path $staging 'packages'
    $plans = @()
    foreach($f in Get-ChildItem -LiteralPath $pkgs -Recurse -File -Filter manifest.json) {
        $m = Get-Content -LiteralPath $f.FullName -Raw | ConvertFrom-Json
        $id = [string]$m.game_id; $v = [string]$m.game_version
        if($id -cnotmatch '^[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$' -or $v -cnotmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$') { throw 'Invalid game identifier or version' }
        if($f.Directory.FullName -ne ([IO.Path]::GetFullPath((Join-Path $pkgs "$id/$v")))) { throw 'Manifest location mismatch' }
        if($m.client_entry -ne 'client/game_client.exe' -or $m.assets_dir -ne 'client/assets') { throw 'Expected standard release package layout' }
        $exe = Join-Path $f.Directory.FullName 'client/game_client.exe'
        if((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash.ToLowerInvariant() -cne $m.client_sha256) { throw 'Client hash mismatch' }
        if(-not (Test-Path (Join-Path $f.Directory.FullName 'server/game_server') -PathType Leaf) -or -not (Test-Path (Join-Path $f.Directory.FullName 'scene.json') -PathType Leaf) -or -not (Test-Path (Join-Path $f.Directory.FullName 'client/assets') -PathType Container)) { throw 'Incomplete game package' }
        $sd = Join-Path $ServerRoot "packages/$id/$v"; $cd = Join-Path $ClientRoot "packages/$id/$v"
        if((Test-Path $sd) -or (Test-Path $cd)) { throw "Package already installed: $id/$v. Do not overwrite a published version." }
        $plans += [pscustomobject]@{Source=$f.Directory.FullName;Server=$sd;Client=$cd}
    }
    if(-not $plans.Count) { throw 'Catalog contains no manifests' }
    foreach($p in $plans) {
        New-Item -ItemType Directory -Force $p.Server,$p.Client | Out-Null
        Copy-Item -Path (Join-Path $p.Source '*') -Destination $p.Server -Recurse
        Copy-Item -LiteralPath (Join-Path $p.Source 'client') -Destination $p.Client -Recurse
    }
    Write-Host 'CATALOG_FILES_OK. Run the server publisher next.'
} finally { Remove-Item -LiteralPath $staging -Recurse -Force }
