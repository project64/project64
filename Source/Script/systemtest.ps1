param(
    [Parameter(Mandatory)] [ValidateSet('Win32', 'x64')] [string] $Platform,
    [Parameter(Mandatory)] [string] $Project64Dir,
    [Parameter(Mandatory)] [string] $Rom,
    [Parameter(Mandatory)] [string] $WorkDir,
    [string] $OpenGLDir,
    [int] $TimeoutSeconds = 600
)
$ErrorActionPreference = 'Stop'

$Rom = Resolve-Path $Rom
$Log = Join-Path $WorkDir 'n64-systemtest.log'
$CpuInterpreter = 1
$RspInterpreter = 0

function Write-Annotation([string] $Message) {
    Write-Host "::error title=n64-systemtest $Platform::$($Message.Replace('%', '%25'))"
}

Remove-Item $WorkDir -Recurse -Force -ErrorAction SilentlyContinue
Copy-Item $Project64Dir $WorkDir -Recurse
if ($OpenGLDir) {
    Copy-Item "$OpenGLDir\opengl32.dll", "$OpenGLDir\libgallium_wgl.dll" $WorkDir
}

@"
[00000000-00000000-C:0]
Good Name=n64-systemtest
CpuType=$CpuInterpreter
"@ | Set-Content "$WorkDir\Config\Project64.rdb.user" -Encoding ascii

@"
[Settings]
Current Language=English
Auto Sleep=0

[Plugin]
Graphics Dll=GFX\GLideN64\GLideN64.dll
Audio Dll=Audio\Project64-Audio.dll
RSP Dll=RSP\Project64-RSP.dll
Controller Dll=Input\PJ64_NRage.dll

[Debugger]
Debugger=1
Emulate Cache=1

[RSP]
CPU Method=$RspInterpreter
"@ | Set-Content "$WorkDir\Config\Project64.cfg" -Encoding ascii

Write-Host "::group::n64-systemtest output ($Platform)"
& "$WorkDir\Project64.exe" --headless --exit-on 'Slowest tests:' --timeout $TimeoutSeconds $Rom | Tee-Object -FilePath $Log
$ExitCode = $LASTEXITCODE
Write-Host '::endgroup::'

$Output = @(Get-Content $Log)
foreach ($Line in $Output -match "^Test '.*' failed:|^Project64 (error|fatal error|break point):") {
    Write-Annotation $Line
}
$Summary = $Output -match '^Finished in ' | Select-Object -First 1
if ($Summary) {
    Write-Host $Summary
}

if ($ExitCode -ne 0) {
    throw "Project64 exited with code $ExitCode"
}
if ($Summary -notmatch 'Base: Failed 0 of ') {
    throw 'n64-systemtest did not pass every test'
}
