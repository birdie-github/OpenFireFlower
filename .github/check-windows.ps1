param([string]$Executable)
$ErrorActionPreference = 'Stop'
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$dumpbin = & $vswhere -latest -products '*' -find 'VC\Tools\MSVC\*\bin\Hostx64\x64\dumpbin.exe' |
    Select-Object -First 1
$headers = & $dumpbin /headers $Executable
if ($LASTEXITCODE -or !($headers -match 'machine \(x64\)') -or !($headers -match 'subsystem \(Windows GUI\)')) {
    throw 'Expected a Windows x64 GUI executable'
}
$imports = & $dumpbin /dependents $Executable
$imports
if ($LASTEXITCODE -or ($imports -match '^\s*(SDL3|VCRUNTIME|MSVCP\d|ucrtbased)')) {
    throw 'Check static SDL and MSVC runtime linkage'
}
