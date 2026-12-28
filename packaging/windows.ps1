$ErrorActionPreference = 'Stop'
function Invoke-CheckedProcess([string]$Program, [string[]]$Options) {
    $process = Start-Process -FilePath $Program -ArgumentList $Options -Wait -PassThru
    if ($process.ExitCode -ne 0) { throw "$Program exited with $($process.ExitCode)" }
}
$version = (Select-String -Path CMakeLists.txt -Pattern 'project\(OmegaPhotobookStudio VERSION ([0-9.]+)').Matches[0].Groups[1].Value
$compiler = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (!(Test-Path $compiler)) {
    choco install innosetup --yes --no-progress
    if ($LASTEXITCODE) { throw 'Inno Setup installation failed' }
}
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$crt = Get-ChildItem "$vs\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT" -Directory | Sort-Object FullName -Descending | Select-Object -First 1
if (!$crt) { throw 'No x64 C++ runtime' }
Copy-Item "$($crt.FullName)\*.dll" stage -Force
Copy-Item "$env:VCPKG_INSTALLATION_ROOT\installed\x64-windows\share\libzip\copyright" stage/libzip-LICENSE.txt
Copy-Item "$env:VCPKG_INSTALLATION_ROOT\installed\x64-windows\share\lcms\copyright" stage/lcms-LICENSE.txt
$librawNotice = "$env:VCPKG_INSTALLATION_ROOT\installed\x64-windows\share\libraw\copyright"
if (Test-Path $librawNotice) {
    Copy-Item $librawNotice stage/libraw-LICENSE.txt
}
& $compiler "/DStudioVersion=$version" packaging/studio.iss
if ($LASTEXITCODE) { throw 'Installer compilation failed' }
$setup = (Get-Item "installer\*-Setup.exe").FullName
$hash = (Get-FileHash $setup -Algorithm SHA256).Hash.ToLower()
"$hash  $(Split-Path $setup -Leaf)" | Set-Content "$setup.sha256" -Encoding ascii
$portable = "installer\Omega-Photobook-Studio-$version-x64-Portable.zip"
if (Test-Path $portable) { Remove-Item $portable -Force }
Compress-Archive -Path "stage\*" -DestinationPath $portable -CompressionLevel Optimal
$pHash = (Get-FileHash $portable -Algorithm SHA256).Hash.ToLower()
"$pHash  $(Split-Path $portable -Leaf)" | Set-Content "$portable.sha256" -Encoding ascii

# Verify the package outside the build tree, without developer Qt on PATH.
$folder = Join-Path $env:RUNNER_TEMP 'Omega Album QA'
$work = Join-Path $env:RUNNER_TEMP 'Album customer files'
New-Item -Type Directory $work | Out-Null
Copy-Item build/layers.ophoto "$work\sample.ophoto"
$original = (Get-FileHash "$work\sample.ophoto").Hash
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
$env:QT_PLUGIN_PATH = $null
$env:QT_QPA_PLATFORM = $null
Set-Location $work
foreach ($pass in 1,2) {
    Invoke-CheckedProcess $setup @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART',('/DIR="' + $folder + '"'))
    Invoke-CheckedProcess "$folder\OmegaPhotobookStudio.exe" @('--smoke')
    Invoke-CheckedProcess "$folder\omega-photobook-cli.exe" @('export','sample.ophoto','--preset','proof','--output',"proof$pass.pdf")
    if ((Get-Item "proof$pass.pdf").Length -lt 1000) { throw 'Proof export failed' }
}
Invoke-CheckedProcess "$folder\unins000.exe" @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART')
if ((Test-Path "$folder\OmegaPhotobookStudio.exe") -or (Get-FileHash sample.ophoto).Hash -ne $original) { throw 'Uninstall check failed' }
