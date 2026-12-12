$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Set-Location $root
if(git status --porcelain --untracked-files=no) { throw 'Commit the tracked release changes first.' }
New-Item -ItemType Directory -Force dist | Out-Null
$zip = Join-Path $root 'dist/YAH-Server-Docker.zip'
if(Test-Path $zip) { throw 'Server ZIP already exists; move it aside.' }
# git archive includes tracked source only; never local secrets, DB volumes or binaries.
& git archive --format=zip --prefix=YAH-Server/ --output=$zip HEAD pom.xml .gitignore .gitattributes .dockerignore compose.db.yaml compose.release.yaml release scripts config src packages data
if($LASTEXITCODE -ne 0) { throw 'Server source bundle failed' }
Write-Host "SERVER_BUNDLE_OK: $zip (Docker builds images on first startup)"
