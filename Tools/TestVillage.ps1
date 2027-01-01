[CmdletBinding()]
param(
    [ValidateSet('All','Logic','Stress','Film')]
    [string]$Suite='All',
    [string]$EditorRoot
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$exe=Join-Path $root 'Builds\Windows\ProjectEden\Binaries\Win64\ProjectEden.exe'
$base='-windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffscreen -unattended -NoSound -nosplash'
$mode='Win64'
if ($EditorRoot) {
    $exe=Join-Path $EditorRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
    $base='"'+$root+'\ProjectEden.uproject" -game -NoLiveCoding -nop4 '+$base
    $mode='Editor'
}
if (!(Test-Path -LiteralPath $exe)) { throw "Missing $exe" }
function Invoke-VillageCheck([string]$Name,[string]$Flag,[string]$Expected,[int]$Hz=60) {
    $log=Join-Path $root "Saved\$mode-$Name.log"
    $fixed=if ($Hz) { "-UseFixedTimeStep -FPS=$Hz" } else { '' }
    $arguments="$base -Eden$Flag $fixed -abslog=""$log"""
    if ($Name -eq 'Miracles' -and (Test-Path -LiteralPath (Join-Path $root 'Content/Local/Citadel.bin'))) {
        $arguments+=' -EdenRequireCitadel'
    }
    $before=Get-Date
    $p=Start-Process -FilePath $exe -PassThru -WindowStyle Hidden -Wait -ArgumentList $arguments
    if ($p.ExitCode -ne 0 -or (Get-Item -LiteralPath $log).LastWriteTime -lt $before) {
        throw "$Name failed with exit code $($p.ExitCode). Check $log"
    }
    $marks=(Select-String -LiteralPath $log -Pattern 'EDEN_|Fatal error|Assertion failed|Ensure condition failed|Failed to compile Material').Line
    $marks | Where-Object { $_ -match 'PASS|FAIL|EDEN_LEDGER' } | Out-Host
    if (!($marks -match $Expected) -or ($Name -in 'Economy','Population' -and !($marks -match 'EDEN_SCENARIOS PASS')) -or ($marks -match 'EDEN_\w+ FAIL\b|Fatal error|Assertion failed|Ensure condition failed|Failed to compile Material|EDEN_VILLAGE_INVARIANT')) {
        throw "Failed $Name. Check $log"
    }
    if ($Name -like 'Village-*') {
        return (($marks -match 'EDEN_LEDGER t=1800\.0 ')[-1] -replace '^.*EDEN_LEDGER','')
    }
}
if ($Suite -in 'All','Logic') {
    $ledger=$null
    foreach ($hz in 30,60,120) {
        $current=Invoke-VillageCheck "Village-$hz" 'VillageTest' 'EDEN_VILLAGE PASS simulated=1800\.0' $hz
        if (!$current -or $current -notmatch 'failed=0 blocked=0$' -or ($ledger -and $current -ne $ledger)) { throw "Inconsistent 1800s ledger at $hz Hz" }
        $ledger=$current
    }
    Invoke-VillageCheck 'Economy' 'EconomyTest' 'EDEN_ECONOMY PASS'
    Invoke-VillageCheck 'Population' 'PopulationTest' 'EDEN_POPULATION PASS'
    Invoke-VillageCheck 'VillagerHand' 'VillagerHandTest' 'EDEN_VILLAGER_HAND PASS'
    Invoke-VillageCheck 'Belief' 'BeliefTest' 'EDEN_BELIEF PASS'
    Invoke-VillageCheck 'Miracles' 'MiraclesTest' 'EDEN_MAGIC PASS'
    Invoke-VillageCheck 'Menu' 'MenuTest' 'EDEN_MENU PASS'
}
if ($Suite -in 'All','Stress') {
    foreach ($n in 44,55,100,250,500) {
        Invoke-VillageCheck "Stress-$n" "VillageStress -EdenCount=$n" "EDEN_STRESS PASS res=1920x1080 population=$n " 0
    }
}
if ($Suite -eq 'Film') {
    $film=if ($EditorRoot) { "$root\Saved\VillageFilm" } else { "$root\Builds\Windows\ProjectEden\Saved\VillageFilm" }
    $start=Get-Date
    Invoke-VillageCheck 'Film' 'VillageFilm' 'EDEN_TOWN id=0' 30
    foreach ($i in 0..119) {
        $shot=Get-Item -LiteralPath (Join-Path $film ('{0:0000}.png' -f $i))
        if ($shot.Length -lt 1024 -or $shot.LastWriteTime -lt $start) { throw "Missing or stale image $shot" }
    }
}
