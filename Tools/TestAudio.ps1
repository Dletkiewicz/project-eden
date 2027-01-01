[CmdletBinding()]
param(
    [ValidateSet('All','Logic','Stress','Film','Supply','Miracles','Gestures','Learning','Mind')]
    [string]$Suite='All',
    [string]$EditorRoot
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$out=Join-Path $root 'Saved\AudioQA'
$mode='Win64'
$exe=Join-Path $root 'Builds\Windows\ProjectEden\Binaries\Win64\ProjectEden.exe'
$scene=Join-Path $root 'Builds\Windows\ProjectEden\Saved\AudioQA\Scene.wav'
$base='-windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffscreen -unattended -nosplash -nop4 -NoCrashDialog'
$offline='-AudioMixer -DeterministicAudio -UseFixedTimeStep -ini:Engine:[ConsoleVariables]:au.NeverMuteNonRealtimeAudioDevices=1'
if ($EditorRoot) {
    $mode='Editor'
    $exe=Join-Path $EditorRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
    $scene=Join-Path $out 'Scene.wav'
    $ddc=Join-Path $root 'Saved\VillageDDC'
    New-Item -ItemType Directory -Force -Path $ddc | Out-Null
    $base="""$root\ProjectEden.uproject"" -game -NoLiveCoding -NoZenAutoLaunch -NoTurnkey -NoAutoSDK -DDC=(InstalledEnginePak,Local) ""-LocalDataCachePath=$ddc"" $base"
}
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Missing $exe" }
New-Item -ItemType Directory -Force -Path $out | Out-Null

function Test-EdenChargePixels([string]$LogPath,[DateTime]$Started) {
    Add-Type -AssemblyName System.Drawing
    $shots=if ($EditorRoot) { Join-Path $root 'Saved/Screenshots/WindowsEditor' }
           else { Join-Path $root 'Builds/Windows/ProjectEden/Saved/Screenshots/Windows' }
    $rings=@(Select-String -LiteralPath $LogPath -Pattern 'EDEN_CHARGE_RING shot=(\w+) x=(\d+) y=(\d+) r=(\d+) alpha=([\d.]+) phase=[\d.]+ hz=([\d.]+)')
    if ($rings.Line -match 'shot=Magic(Ready|Food|Grain|Paused) ') { throw 'Pulse continued after charging' }
    $previous=0
    $visible=0
    foreach ($name in 'MagicStill','MagicCharge','MagicNear','MagicAway','MagicBehind') {
        $rows=@($rings | Where-Object { $_.Matches[0].Groups[1].Value -eq $name })
        if ($rows.Count -ne 1) { throw "Expected one pulse in $name, got $($rows.Count)" }
        $values=$rows[0].Matches[0].Groups
        $hz=[double]$values[6].Value
        if ($hz -le $previous) { throw "Pulse did not accelerate at $name" }
        $previous=$hz
        $path=Join-Path $shots "$name.png"
        if ((Get-Item -LiteralPath $path).LastWriteTimeUtc -lt $Started) { throw "Stale screenshot $path" }
        # The apple and bowl have their own red lighting. Sample the other
        # views when the pulse has not faded into the palm yet.
        if ($name -in 'MagicStill','MagicNear' -or [double]$values[5].Value -lt .25) { continue }
        $x=[int]$values[2].Value
        $y=[int]$values[3].Value
        $r=[int]$values[4].Value
        $bitmap=[Drawing.Bitmap]::new($path)
        $red=0
        try {
            # Compare the soft rim against the local background on both sides.
            for ($i=0; $i -lt 24; ++$i) {
                $dx=$r*[Math]::Cos($i*[Math]::PI/12)/20
                $dy=$r*[Math]::Sin($i*[Math]::PI/12)/20
                $background=0
                $peak=-256
                foreach ($k in 15,18,19,20,21,22,23,30) {
                    $p=$bitmap.GetPixel([int]($x+$dx*$k),[int]($y+$dy*$k))
                    $signal=$p.R-.5*($p.G+$p.B)
                    if ($k -eq 15 -or $k -eq 30) { $background+=.5*$signal }
                    elseif ($signal -gt $peak) { $peak=$signal }
                }
                if ($peak-$background -ge 15) { ++$red }
            }
        } finally { $bitmap.Dispose() }
        Write-Host "EDEN_CHARGE_PIXELS shot=$name spokes=$red/24 hz=$hz"
        if ($red -ge 14) { ++$visible }
    }
    if ($visible -lt 2) { throw "Expected a red pulse in at least two clear views, got $visible" }
}

function Invoke-EdenAudioCheck([string]$Name,[string]$Flags,[string[]]$Expected) {
    $log=Join-Path $out "$mode-$Name.log"
    $started=[DateTime]::UtcNow
    $arguments="$base $Flags -abslog=""$log"""
    $p=Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -Wait -ArgumentList $arguments
    if ($p.ExitCode -ne 0 -or (Get-Item -LiteralPath $log).LastWriteTimeUtc -lt $started) {
        throw "$Name failed with exit code $($p.ExitCode). Check $log"
    }
    $bad='EDEN_\w+ FAIL\b|EDEN_VILLAGE_INVARIANT|Fatal error|Assertion failed|Ensure condition failed|Failed to compile Material'
    $keep='EDEN_(AUDIO (PASS|FAIL)|AUDIO_(CAPTURE|STATS|MIXER|BANK)|STRESS |LEDGER t=1800\.0 |VILLAGE |SUPPLY[ _]|MAGIC[ _]|DOSE |CAST |PULSE |GESTURE[ _]|LESSON |LEARNING[ _]|MIND |CUE .*name=Miracle(Gesture|FoodVoice|HealVoice|Cancel) )'
    $lines=@(Select-String -LiteralPath $log -Pattern $bad,$keep | ForEach-Object { $_.Line })
    $lines | Select-Object -Last 8 | Out-Host
    if ($lines -match $bad) { throw "Failed $Name. Check $log" }
    foreach ($marker in $Expected) {
        if (!($lines -match $marker)) { throw "Missing $marker in $log" }
    }
    if ($Name -like 'Miracles-*') { Test-EdenChargePixels $log $started }
    if ($Name -like 'Ledger-*') {
        return (($lines -match 'EDEN_LEDGER t=1800\.0 ')[-1] -replace '^.*EDEN_LEDGER ','')
    }
}

function Test-EdenAudioScene([int]$Hz) {
    $started=[DateTime]::UtcNow
    Invoke-EdenAudioCheck "Scene-$Hz" "-EdenAudioTest $offline -FPS=$Hz" @(
        'EDEN_AUDIO_BANK loaded=(227|231|235|239|240|241) missingGroups=0','EDEN_AUDIO PASS\b','EDEN_AUDIO_STATS ready=1 .*dropped=0','EDEN_AUDIO_CAPTURE signal=1 .*clipped=0 invalid=0 truncated=0 saved=1'
    )
    $file=Get-Item -LiteralPath $scene
    if ($file.LastWriteTimeUtc -lt $started -or $file.Length -le 44) { throw "Stale or empty $scene" }
    # SerializeWaveFile produces a 44-byte PCM header. Verify the file belongs
    # to this run and that its size agrees with the declared stereo PCM data.
    $stream=[IO.File]::OpenRead($scene)
    try {
        $header=New-Object byte[] 44
        if ($stream.Read($header,0,44) -ne 44 -or
            [Text.Encoding]::ASCII.GetString($header,0,4) -ne 'RIFF' -or
            [Text.Encoding]::ASCII.GetString($header,8,4) -ne 'WAVE' -or
            [BitConverter]::ToUInt16($header,20) -ne 1 -or
            [BitConverter]::ToUInt16($header,22) -ne 2 -or
            [BitConverter]::ToUInt16($header,34) -ne 16 -or
            [BitConverter]::ToUInt32($header,24) -eq 0 -or
            [Math]::Abs(($file.Length-44)/(4*[BitConverter]::ToUInt32($header,24))-31) -gt .08 -or
            [BitConverter]::ToUInt32($header,40) -ne $file.Length-44) {
            throw "Malformed stereo WAV $scene"
        }
    } finally { $stream.Dispose() }
    Copy-Item -LiteralPath $scene -Destination (Join-Path $out "$mode-$Hz.wav") -Force
}

$oldTemp=$env:TEMP
$oldTmp=$env:TMP
try {
    $env:TMP=Join-Path $root 'Saved'
    $env:TEMP=$env:TMP
    if ($Suite -in 'All','Mind') {
        foreach ($hz in 30,60,120) {
            Invoke-EdenAudioCheck "Mind-$hz" "-EdenMindTest $offline -FPS=$hz" @(
                "EDEN_MIND PASS hz=$hz ",
                'EDEN_AUDIO_STATS ready=1 .*dropped=0'
            )
        }
    }
    if ($Suite -in 'All','Learning') {
        foreach ($hz in 30,60,120) {
            Invoke-EdenAudioCheck "Learning-$hz" "-EdenLearningTest $offline -FPS=$hz" @(
                'EDEN_LESSON spell=Food .*training=1 points=6 percent=100',
                'EDEN_LESSON spell=Heal .*training=1 points=6 percent=100',
                'EDEN_LEARNING_RULES PASS fast=2/2 classic=9/11 gap=10/51',
                "EDEN_LEARNING PASS hz=$hz food=100 delivered=704",
                'EDEN_AUDIO_STATS ready=1 .*dropped=0'
            )
        }
    }
    if ($Suite -in 'All','Gestures') {
        $samples=Join-Path $root 'Saved/GestureSamples.txt'
        if (!(Test-Path -LiteralPath $samples) -and (Test-Path -LiteralPath (Join-Path $root 'Data.zip'))) {
            & python (Join-Path $PSScriptRoot 'gesture_samples.py')
            if ($LASTEXITCODE) { throw 'Unable to prepare gesture samples' }
        }
        $sampleFlag=''
        $checks=@('name=MiracleGesture row=35','name=MiracleFoodVoice row=4','name=MiracleHealVoice row=6','name=MiracleCancel row=118','EDEN_GESTURE_FREEHAND PASS',
            'EDEN_AUDIO_STATS ready=1 .*dropped=0')
        if (Test-Path -LiteralPath $samples) {
            $sampleFlag="-EdenGestureSamples=""$samples"""
            $checks+='EDEN_GESTURE_SAMPLES matched=19 total=19'
        } else {
            Write-Warning 'No local Data.zip or GestureSamples.txt, testing gameplay without recorded traces'
        }
        foreach ($hz in 30,60,120) {
            Invoke-EdenAudioCheck "Gestures-$hz" "-EdenGestureTest $sampleFlag $offline -FPS=$hz" ($checks+"EDEN_GESTURE PASS hz=$hz signs=4")
        }
    }
    if ($Suite -in 'All','Miracles') {
        foreach ($hz in 30,60,120) {
            Invoke-EdenAudioCheck "Miracles-$hz" "-EdenMiraclesTest $offline -FPS=$hz" @(
                'EDEN_PULSE level=0\.10 cyclesPerSecond=0\.7725','EDEN_PULSE level=0\.50 cyclesPerSecond=1\.3125',
                'EDEN_PULSE level=0\.90 cyclesPerSecond=2\.5725','EDEN_MAGIC PASS',"EDEN_DOSE hz=$hz frames=$($hz*4) total=704",'EDEN_CAST store=326 court=378 total=704 held=4\.000',
                'EDEN_MAGIC_SOUND heal=1 food=2 select=[1-9]\d* fail=1 flow=[1-9]\d* ready=[1-9]\d* healVoice=3 foodVoice=3','EDEN_AUDIO_STATS ready=1 .*dropped=0'
            )
        }
    }
    if ($Suite -in 'All','Supply') {
        foreach ($hz in 30,60,120) {
            Invoke-EdenAudioCheck "Supply-$hz" "-EdenSupplyTest $offline -FPS=$hz" @(
                'EDEN_SUPPLY PASS','EDEN_SUPPLY_SOUND food=[1-9]','EDEN_AUDIO_STATS ready=1 .*dropped=0 limited=0'
            )
        }
    }
    if ($Suite -eq 'Film') { Test-EdenAudioScene 60 }
    if ($Suite -in 'All','Logic') {
        foreach ($hz in 30,60,120) { Test-EdenAudioScene $hz }
        $expected=@('EDEN_VILLAGE PASS simulated=1800\.0','EDEN_LEDGER t=1800\.0 ')
        $on=Invoke-EdenAudioCheck 'Ledger-On' "-EdenVillageTest $offline -FPS=60" ($expected+'EDEN_AUDIO_STATS ready=1 .*dropped=0')
        $off=Invoke-EdenAudioCheck 'Ledger-Off' '-EdenVillageTest -NoSound -UseFixedTimeStep -FPS=60' $expected
        if (!$on -or $on -ne $off) { throw "Audio changed the 1800s ledger. Check $out" }
        Write-Output "EDEN_AUDIO_LEDGER PASS $on"
    }
    if ($Suite -in 'All','Stress') {
        # Equal simulated time and camera for each pair. The benchmark
        # itself measures wall time with FPlatformTime::Seconds.
        $step='-UseFixedTimeStep -FPS=240'
        foreach ($n in 44,55,100,250,500) {
            $expected=@("EDEN_STRESS PASS res=1920x1080 population=$n ")
            Invoke-EdenAudioCheck "Stress-$n-On" "-EdenAudioStress -EdenCount=$n -AudioMixer $step" ($expected+'EDEN_AUDIO_STATS ready=1 .*dropped=0')
            Invoke-EdenAudioCheck "Stress-$n-Off" "-EdenVillageStress -EdenCount=$n -NoSound $step" $expected
        }
    }
} finally {
    $env:TEMP=$oldTemp
    $env:TMP=$oldTmp
}
