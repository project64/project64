param(
    [Parameter(Mandatory)] [ValidateSet('Win32', 'x64')] [string] $Platform,
    [Parameter(Mandatory)] [string] $Project64Dir,
    [Parameter(Mandatory)] [string] $Rom,
    [Parameter(Mandatory)] [string] $WorkDir,
    [string] $OpenGLDir,
    [int] $TimeoutSeconds = 600,
    [int] $MaxTimingFailures,
    [switch] $CycleAccurate
)
$ErrorActionPreference = 'Stop'

$Rom = Resolve-Path $Rom
$RunName = "$([IO.Path]::GetFileNameWithoutExtension($Rom)) $Platform"
$Log = Join-Path $WorkDir 'n64-systemtest.log'
$CpuInterpreter = 1
$CounterFactor = if ($CycleAccurate) { '-1' } else { '2' }
$RspInterpreter = 0

function Write-Annotation([string] $Message, [string] $Level = 'error') {
    Write-Host "::$Level title=$RunName::$($Message.Replace('%', '%25'))"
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
Counter Factor=$CounterFactor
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

Write-Host "::group::$RunName output"
& "$WorkDir\Project64.exe" --headless --exit-on 'Slowest tests:' --timeout $TimeoutSeconds $Rom | Tee-Object -FilePath $Log
$ExitCode = $LASTEXITCODE
Write-Host '::endgroup::'

$Output = @(Get-Content $Log)
foreach ($Line in $Output -match '^Project64 (error|fatal error|break point):') {
    Write-Annotation $Line
}
foreach ($Line in $Output -match '^(Finished in |[\w-]+: Failed \d+ of )') {
    Write-Host $Line
}

$Problems = @()
if ($ExitCode -ne 0) {
    $Problems += "Project64 exited with code $ExitCode"
}
if (-not ($Output -match '^Finished in .*Base: Failed 0 of ')) {
    $Problems += 'n64-systemtest did not pass every base test'
}
if ($PSBoundParameters.ContainsKey('MaxTimingFailures')) {
    $TimingSummary = @($Output -match '^Timing: Failed \d+ of ')[0]
    if ($TimingSummary -notmatch '^Timing: Failed (\d+) of ') {
        $Problems += 'n64-systemtest printed no timing summary'
    }
    elseif ([int]$Matches[1] -gt $MaxTimingFailures) {
        $Problems += "timing failures rose to $($Matches[1]), more than the allowed $MaxTimingFailures"
    }
    elseif ([int]$Matches[1] -lt $MaxTimingFailures) {
        Write-Annotation "Timing failures dropped to $($Matches[1]); lower the allowed count from $MaxTimingFailures" 'warning'
    }
}

if ($Problems.Count -ne 0) {
    foreach ($Line in $Output -match "^Test '.*' failed:") {
        Write-Annotation $Line
    }
    throw ($Problems -join '; ')
}
