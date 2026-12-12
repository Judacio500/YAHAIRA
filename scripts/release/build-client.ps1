param([string]$Truststore = '', [switch]$Console)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Set-Location $root
if(-not $Truststore) { $Truststore = Join-Path $root 'config/tls/generated/truststore.jks' }
if(-not (Test-Path -LiteralPath $Truststore -PathType Leaf)) { throw 'Start local server first or pass -Truststore with its public JKS.' }
$Truststore = (Resolve-Path -LiteralPath $Truststore).Path
$dist = Join-Path $root 'dist'
$inputDir = Join-Path $dist 'client-input'
$app = Join-Path $dist 'YAH-Client'
if((Test-Path $app) -or (Test-Path $inputDir)) { throw 'dist/YAH-Client or dist/client-input exists. Move it aside to preserve installed games.' }
New-Item -ItemType Directory -Force $inputDir | Out-Null
& mvn -B -ntp -pl src/client -am install -DskipTests
if($LASTEXITCODE -ne 0) { throw 'Maven client build failed' }
& mvn -B -ntp -pl src/client dependency:copy-dependencies '-DincludeScope=runtime' "-DoutputDirectory=$inputDir"
if($LASTEXITCODE -ne 0) { throw 'Maven dependency staging failed' }
Copy-Item -LiteralPath 'src/client/target/yah-client-0.1.0-SNAPSHOT.jar' -Destination (Join-Path $inputDir 'yah-client.jar')
$jp = @('--type','app-image','--name','YAH-Client','--input',$inputDir,'--main-jar','yah-client.jar','--main-class','io.github.judacio500.yahplatform.client.ReleaseLauncher','--dest',$dist,'--app-version','0.1.0','--add-modules','java.se,jdk.unsupported,jdk.crypto.ec,jdk.zipfs,jdk.charsets,jdk.localedata,jdk.security.auth,jdk.security.jgss')
if($Console) { $jp += '--win-console' }
& jpackage @jp
if($LASTEXITCODE -ne 0) { throw 'jpackage failed' }
New-Item -ItemType Directory -Force (Join-Path $app 'config'),(Join-Path $app 'packages') | Out-Null
Copy-Item -LiteralPath $Truststore -Destination (Join-Path $app 'config/truststore.jks')
Set-Content -Path (Join-Path $app 'packages/.gitkeep') -Value ''
Set-Content -Path (Join-Path $app 'README.txt') -Value @'
YAH Platform 0.1.0 (local Windows client)
Open YAH-Client.exe. Start the matching Docker server first.
The public truststore in config/truststore.jks must be from that server.
For another installation, replace only this public truststore; never copy server.jks.
Install trusted game client packages in packages/<game-id>/<version>/client/.
No Java, Maven or GCC installation required to run the application.
'@
Remove-Item -LiteralPath $inputDir -Recurse -Force
$zip = Join-Path $dist 'YAH-Client-Windows-x64.zip'
if(Test-Path $zip) { throw 'Client ZIP already exists; move it aside.' }
Compress-Archive -Path $app -DestinationPath $zip
Write-Host "CLIENT_BUILD_OK: $zip"
