[CmdletBinding()]
param(
    [ValidateSet(30,60,120)][int]$Hz=60,
    [string]$EditorRoot
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$mode='Win64'
$game=Join-Path $root 'Builds\Windows\ProjectEden'
$exe=Join-Path $game 'Binaries\Win64\ProjectEden.exe'
$base="-windowed -ResX=1600 -ResY=900 -ForceRes -RenderOffscreen -unattended -nosplash -nop4 -NoCrashDialog -UseFixedTimeStep -FPS=$Hz -AudioMixer -DeterministicAudio -ini:Engine:[ConsoleVariables]:au.NeverMuteNonRealtimeAudioDevices=1"
if ($EditorRoot) {
    $mode='Editor'
    $game=$root
    $exe=Join-Path $EditorRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
    $base="""$root\ProjectEden.uproject"" -game -NoLiveCoding -NoZenAutoLaunch -NoTurnkey -NoAutoSDK -DDC=(InstalledEnginePak,Local) ""-LocalDataCachePath=$root\Saved\VillageDDC"" $base"
}
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Missing $exe" }
$qa=Join-Path $game 'Saved\MemoryQA'
$profile=Join-Path $qa 'Calf.mind'
$backup="$profile.bak"
$run=Join-Path $qa "$mode-$Hz-$([guid]::NewGuid().ToString('N'))"
$before=Join-Path $run 'Before'

function Invoke-EdenBrainCheck([string]$Flag,[string]$Expected) {
    $log=Join-Path $run "$Flag.log"
    $argsLine="$base -Eden$Flag -abslog=""$log"""
    $p=Start-Process -FilePath $exe -ArgumentList $argsLine -WindowStyle Hidden -PassThru -Wait
    if ($p.ExitCode -ne 0 -or !(Test-Path -LiteralPath $log -PathType Leaf)) {
        throw "$Flag failed with exit code $($p.ExitCode). Check $log"
    }
    $bad='EDEN_\w+ FAIL\b|EDEN_VILLAGE_INVARIANT|Fatal error|Assertion failed|Ensure condition failed|Failed to compile Material'
    $lines=@(Select-String -LiteralPath $log -Pattern $bad,'EDEN_(BRAIN|RECALL|RECOVER|PROTECT|MEMORY) ' | ForEach-Object { $_.Line })
    $lines | Select-Object -Last 8 | Out-Host
    if ($lines -match $bad -or !($lines -match "EDEN_$Expected PASS\b")) {
        throw "Failed $Flag. Check $log"
    }
}

function Get-EdenBrainStamp([string]$Path) {
    return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash + '/' + (Get-Item -LiteralPath $Path).LastWriteTimeUtc.Ticks
}

# FCrc::MemCrc32 over the payload and header, excluding the four-byte trailer.
function Get-EdenBrainCrc([byte[]]$Data) {
    $crc=[uint32]::MaxValue
    for ($i=0; $i -lt $Data.Length-4; ++$i) {
        $crc=$crc -bxor [uint32]$Data[$i]
        for ($bit=0; $bit -lt 8; ++$bit) {
            $mask=if ($crc -band 1) { [uint32]3988292384 } else { [uint32]0 }
            $crc=($crc -shr 1) -bxor $mask
        }
    }
    return $crc -bxor [uint32]::MaxValue
}

# Use a private, non-redirected QA directory. Serialize suites per game root.
New-Item -ItemType Directory -Force -Path $qa | Out-Null
if ((Get-Item -LiteralPath $qa).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Unexpected link at $qa" }
$lock=[IO.File]::Open((Join-Path $qa 'Suite.lock'),'OpenOrCreate','ReadWrite','None')
$started=$false
$paths=@($profile,$backup,"$profile.tmp","$backup.tmp")
try {
    New-Item -ItemType Directory -Path $run,$before | Out-Null
    Write-Host "EDEN_BRAIN_QA mode=$mode hz=$Hz folder=$run"
    foreach ($path in $paths) {
        if (Test-Path -LiteralPath $path) {
            $file=Get-Item -LiteralPath $path
            if ($file.PSIsContainer -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
                throw "Unexpected QA entry $path"
            }
            Move-Item -LiteralPath $path -Destination $before
        }
    }
    $started=$true
    Invoke-EdenBrainCheck 'BrainTest' 'BRAIN'
    $stamp=Get-EdenBrainStamp $profile
    $copyStamp=Get-EdenBrainStamp $backup
    $data=[IO.File]::ReadAllBytes($profile)
    if ($data.Length -lt 12 -or [Text.Encoding]::ASCII.GetString($data,0,4) -ne 'CALM' -or
        [BitConverter]::ToUInt32($data,4) -ne 2 -or
        [BitConverter]::ToUInt32($data,$data.Length-4) -ne (Get-EdenBrainCrc $data)) {
        throw 'Invalid version, profile or CRC in first save'
    }

    Invoke-EdenBrainCheck 'BrainRecall' 'RECALL'
    $trained=(Select-String -LiteralPath (Join-Path $run 'BrainTest.log') -Pattern 'EDEN_FORECAST trained (.+)$').Matches
    $loaded=(Select-String -LiteralPath (Join-Path $run 'BrainRecall.log') -Pattern 'EDEN_FORECAST reload (.+)$').Matches
    if ($trained.Count -ne 1 -or $loaded.Count -ne 1 -or $trained[0].Groups[1].Value -ne $loaded[0].Groups[1].Value) {
        throw 'Missing or unequal forecasts after restart'
    }
    Write-Host ('EDEN_FORECAST PASS '+$loaded[0].Groups[1].Value)
    if ($stamp -ne (Get-EdenBrainStamp $profile) -or $copyStamp -ne (Get-EdenBrainStamp $backup)) {
        throw 'Recall rewrote unchanged knowledge'
    }

    Copy-Item -LiteralPath $profile -Destination $backup -Force
    $copyStamp=Get-EdenBrainStamp $backup
    $damaged=$data.Clone()
    $damaged[-1]=$damaged[-1] -bxor 1
    [IO.File]::WriteAllBytes($profile,$damaged)
    Invoke-EdenBrainCheck 'BrainRecover' 'RECOVER'
    if ($copyStamp -ne (Get-EdenBrainStamp $backup) -or
        (Get-FileHash -LiteralPath $profile).Hash -ne (Get-FileHash -LiteralPath $backup).Hash) {
        throw 'Recovery failed to restore the previous profile or changed its backup'
    }

    # A future version with an intact checksum must stay untouched even
    # when there is a readable older backup next to it.
    Copy-Item -LiteralPath $profile -Destination (Join-Path $run 'Recovered.mind')
    $data[4]=3
    [BitConverter]::GetBytes([uint32](Get-EdenBrainCrc $data)).CopyTo($data,$data.Length-4)
    [IO.File]::WriteAllBytes($profile,$data)
    $protectedStamp=Get-EdenBrainStamp $profile
    Invoke-EdenBrainCheck 'BrainProtect' 'PROTECT'
    if ($protectedStamp -ne (Get-EdenBrainStamp $profile) -or $copyStamp -ne (Get-EdenBrainStamp $backup)) {
        throw 'Unsupported profile or backup was overwritten'
    }
} finally {
    try {
        foreach ($path in $paths) {
            if ($started -and (Test-Path -LiteralPath $path -PathType Leaf)) {
                Move-Item -LiteralPath $path -Destination $run
            }
            $original=Join-Path $before (Split-Path $path -Leaf)
            if (Test-Path -LiteralPath $original -PathType Leaf) {
                Move-Item -LiteralPath $original -Destination $path
            }
        }
    } finally { $lock.Dispose() }
}
Write-Host "EDEN_BRAIN_QA PASS mode=$mode hz=$Hz folder=$run"
