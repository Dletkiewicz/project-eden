[CmdletBinding()]
param(
    [ValidateSet('Prepare','Import','Build','Assets','Editor','Play','Package','Test','Tour','Living')]
    [string]$Task='Prepare',
    [string]$Game='C:\Games\Black and White Complete Collection',
    [string]$EngineRoot=$env:UE_59_ROOT
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$project=Join-Path $root ProjectEden.uproject
if (!$EngineRoot) {
    $EngineRoot=Get-ItemPropertyValue 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -Name '5.9' -ErrorAction SilentlyContinue
    if (!$EngineRoot) { $EngineRoot="$HOME\Epic Games\UE_5.9" }
}
$engine=Join-Path $EngineRoot Engine
$editor=Join-Path $engine Binaries\Win64\UnrealEditor.exe
$editorCmd=Join-Path $engine Binaries\Win64\UnrealEditor-Cmd.exe
$gameExe=Join-Path $root Builds\Windows\ProjectEden.exe
function Invoke-EdenCommand([string]$Program,[string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program exited with $LASTEXITCODE" }
}
function Invoke-EdenImport {
    foreach ($tool in 'inventory','terrain','land1','props','hand') {
        Invoke-EdenCommand python @("Tools/$tool.py",'--game',$Game)
    }
    Invoke-EdenCommand python @('Tools/trees.py','--game',$Game)
    Invoke-EdenCommand python @('Tools/fidelity.py','--root',$Game)
}
function Build-EdenEditor {
    Invoke-EdenCommand "$engine\Build\BatchFiles\Build.bat" @('ProjectEdenEditor','Win64','Development',"-Project=$project",'-WaitMutex','-NoHotReloadFromIDE','-MaxParallelActions=7')
}
function New-EdenAssets {
    foreach ($tool in 'materials','level') {
        $mode=if ($tool -eq 'level') {'-nullrhi'} else {'-AllowCommandletRendering'}
        $log="$root\Saved\$tool.log"
        Invoke-EdenCommand $editorCmd @($project,'-run=pythonscript',"-script=$PSScriptRoot\$tool.py",$mode,'-unattended','-nosplash','-nop4','-NoSound',"-abslog=$log")
        if (!(Select-String -Quiet -LiteralPath $log -Pattern "EDEN_$($tool.ToUpper())_READY") -or
            (Select-String -Quiet -LiteralPath $log -Pattern 'Failed to compile Material')) { throw "Check $log" }
    }
}
function Test-EdenLiving {
    if (!(Test-Path -LiteralPath $gameExe)) { throw 'Run the Package task first.' }
    foreach ($hz in 30,60,120) {
        $log="$root\Saved\living-win64-$hz.log"
        $started=Get-Date
        $process=Start-Process -FilePath $gameExe -PassThru -Wait -WindowStyle Hidden -ArgumentList "-windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffscreen -EdenLiving -EdenHz=$hz -UseFixedTimeStep -FPS=$hz -unattended -NoSound -abslog=""$log"""
        $markers=Select-String -LiteralPath $log -CaseSensitive -Pattern 'EDEN_LIVING|Error:|Failed to compile'
        $markers.Line
        if ($process.ExitCode -ne 0 -or !($markers.Line -match "EDEN_LIVING PASS hz=$hz frames=$($hz*6) ") -or
            ($markers.Line -match 'Error:|Failed to compile')) { throw "Living Hand failed at $hz Hz. Check $log" }
        foreach ($name in 'Idle','Sweep','Hover','Grip','Release','Drag') {
            $shot=Get-Item -LiteralPath "$root\Builds\Windows\ProjectEden\Saved\Screenshots\Windows\Living$name.png"
            if ($shot.Length -lt 1024 -or $shot.LastWriteTime -lt $started) { throw "Missing or stale image $shot" }
        }
    }
}
function Test-EdenTour {
    if (!(Test-Path -LiteralPath $gameExe)) { throw 'Run the Package task first.' }
    $log="$root\Saved\win64-tour.log"
    $started=Get-Date
    $process=Start-Process -FilePath $gameExe -PassThru -Wait -WindowStyle Hidden -ArgumentList "-windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffscreen -EdenTour -EdenReference=""$Game\Data\HandDemo"" -unattended -NoSound -abslog=""$log"""
    $markers=Select-String -LiteralPath $log -CaseSensitive -Pattern 'EDEN_|Error:|Failed to compile'
    $markers.Line
    if ($process.ExitCode -ne 0 -or !($markers.Line -match 'EDEN_CONTROLS PASS') -or !($markers.Line -match 'EDEN_POINTER PASS') -or !($markers.Line -match 'EDEN_NAVIGATION PASS') -or
        !($markers.Line -match 'EDEN_HAND_MODEL vertices=141 triangles=169') -or !($markers.Line -match 'EDEN_OPENING PASS') -or !($markers.Line -match 'EDEN_HAND_COLLISION PASS') -or !($markers.Line -match 'EDEN_TOUR 1920x1080') -or ($markers.Line -match 'Error:|Failed to compile') -or
        @($markers.Line -match 'EDEN_SHOT').Count -ne 5) { throw "Check $log" }
    if (@($markers.Line -match 'EDEN_DEMO').Count -ne 3 -or
        @($markers.Line -match 'EDEN_CONTACT').Count -ne 5) { throw "Missing reference or contact data" }
    $spans=@{}
    foreach ($line in $markers.Line) {
        if ($line -match 'EDEN_DEMO (\w+) n=(\d+) angleRmsDeg=([0-9.]+) eyeRmsM=([0-9.]+)') {
            if ([int]$Matches[2] -lt 300 -or [double]$Matches[3] -gt 2 -or [double]$Matches[4] -gt 2) {
                throw "Camera comparison failed for $($Matches[1])"
            }
        }
        if ($line -match 'EDEN_CONTACT view=\d+ tipCm=([-0-9.]+)') {
            if ([double]$Matches[1] -lt 0 -or [double]$Matches[1] -gt 30) {
                throw "Unexpected pointer clearance in $log"
            }
        }
        if ($line -match 'EDEN_SCALE view=(\d+) .*width=([0-9.]+) height=([0-9.]+)') {
            $spans[$Matches[1]]=[math]::Max([double]$Matches[2],[double]$Matches[3])
        }
    }
    if ($spans.Count -ne 5 -or $spans['4'] -le $spans['1'] -or $spans['1'] -le $spans['0'] -or
        $spans['0'] -le $spans['2'] -or $spans['2'] -lt 40) { throw "Unexpected hand scale in $log" }
    foreach ($index in @("Eden0","Eden1","Eden2","Eden3","Eden4","HandGrip","HandThrow","OpeningGrip")) {
        $shot=Get-Item -LiteralPath "$root\Builds\Windows\ProjectEden\Saved\Screenshots\Windows\${index}.png"
        if ($shot.Length -lt 1024 -or $shot.LastWriteTime -lt $started) { throw "Missing or stale image $shot" }
    }
}
Push-Location -LiteralPath $root
try {
    New-Item -ItemType Directory -Force Saved | Out-Null
    switch ($Task) {
        Prepare { Invoke-EdenImport; Build-EdenEditor; New-EdenAssets }
        Import { Invoke-EdenImport }
        Build { Build-EdenEditor }
        Assets { New-EdenAssets }
        Test { Invoke-EdenCommand python @('-m','unittest','discover','-s','Tools','-v') }
        Editor { Start-Process $editor -ArgumentList ('"'+$project+'"') }
        Play { Start-Process $gameExe -ArgumentList '-windowed -ResX=1600 -ResY=900' }
        Package {
            Invoke-EdenCommand "$engine\Build\BatchFiles\RunUAT.bat" @('BuildCookRun',"-project=$project",'-noP4','-platform=Win64','-clientconfig=Development','-build','-cook','-map=/Game/Generated/FirstIsland','-stage','-pak','-iostore','-archive',"-archivedirectory=$root\Builds",'-unattended','-utf8output','-nocompileeditor')
        }
        Tour { Test-EdenTour }
        Living { Test-EdenLiving }
    }
} finally { Pop-Location }
