[CmdletBinding()]
param(
    [Parameter(Mandatory,Position=0)]
    [ValidateSet('Inspect','Copy','Export','Import','Reset')]
    [string]$Action,
    [Parameter(Mandatory,Position=1)]
    [string]$Slot,
    [Parameter(Position=2)]
    [string]$Name,
    [switch]$Editor
)

$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$lab=if ($Editor) { 'Saved\MindLab' } else { 'Builds\Windows\ProjectEden\Saved\MindLab' }
$archive='Saved\MindArchive'

# Identifiers only. No user-supplied path, extension or wildcard is accepted.
function Assert-EdenLabName([string]$Value) {
    if ($Value -cnotmatch '\A[\p{L}\p{Nd}_-]{1,32}\z' -or
        $Value -match '\A(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9]|SaveGames|MemoryQA)\z') {
        throw 'Invalid lab name. Use 1-32 letters, digits, hyphens or underscores.'
    }
}

function Get-EdenLabPath([string]$Base,[string]$Leaf) {
    Assert-EdenLabName $Leaf
    $current=$root
    foreach ($part in (($Base+'\'+$Leaf).Split('\'))) {
        $current=[IO.Path]::GetFullPath([IO.Path]::Combine($current,$part))
        if (!$current.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase)) { throw 'Outside project' }
        if (Test-Path -LiteralPath $current) {
            $item=Get-Item -LiteralPath $current -Force
            if (!$item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
                throw "Unexpected directory or link: $current"
            }
        }
    }
    return $current
}

# Same reflected CRC32 as FCrc::MemCrc32, excluding the little-endian trailer.
function Get-EdenLabCrc([byte[]]$Data) {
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

function Read-EdenLabSlot([string]$Folder) {
    $entries=@(Get-ChildItem -LiteralPath $Folder -Force)
    if (!$entries.Count) { throw "Empty lab slot: $Folder" }
    foreach ($entry in $entries) {
        if ($entry.PSIsContainer -or ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
            $entry.LinkType -or $entry.Name -cnotmatch '\ACalf(Classic)?\.mind(\.bak)?\z') {
            throw "Unexpected entry or link: $($entry.Name)"
        }
        if ($entry.Name.EndsWith('.bak') -and $entry.Name.Substring(0,$entry.Name.Length-4) -cnotin $entries.Name) {
            throw "Missing primary profile for $($entry.Name)"
        }
        if ($entry.Length -lt 12 -or $entry.Length -gt 65536) { throw "Invalid size: $($entry.Name)" }
        $data=[IO.File]::ReadAllBytes($entry.FullName)
        if ($data.Length -ne $entry.Length) { throw "File changed: $($entry.Name)" }
        $revision=[BitConverter]::ToUInt16($data,4)
        $profile=[BitConverter]::ToUInt16($data,6)
        if ([Text.Encoding]::ASCII.GetString($data,0,4) -cne 'CALM' -or $revision -notin 1,2 -or
            $profile -ne [int]$entry.Name.StartsWith('CalfClassic')) {
            throw "Invalid header, revision or lesson mode: $($entry.Name)"
        }
        $crc=[BitConverter]::ToUInt32($data,$data.Length-4)
        if ($crc -ne (Get-EdenLabCrc $data)) { throw "CRC mismatch: $($entry.Name)" }
        [pscustomobject]@{Name=$entry.Name;Data=$data;Revision=$revision;Crc=$crc.ToString('X8')}
    }
}

if ($Action -in 'Copy','Export','Import') { Assert-EdenLabName $Name }
elseif ($PSBoundParameters.ContainsKey('Name')) { throw "Unexpected name for $Action" }
$live=Get-EdenLabPath $lab $Slot
$source=if ($Action -eq 'Import') { Get-EdenLabPath $archive $Name } else { $live }
$target=switch ($Action) {
    'Copy'   { Get-EdenLabPath $lab $Name }
    'Export' { Get-EdenLabPath $archive $Name }
    'Import' { $live }
    'Reset'  {
        $Name='reset_'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmss')+'_'+[guid]::NewGuid().ToString('N').Substring(0,8)
        Get-EdenLabPath $archive $Name
    }
}
if ($target -and (Test-Path -LiteralPath $target)) { throw "Destination already exists: $target" }
$files=@(Read-EdenLabSlot $source)
foreach ($file in $files) {
    Write-Host "EDEN_MINDLAB file=$($file.Name) v=$($file.Revision) bytes=$($file.Data.Length) crc=$($file.Crc)"
}
if ($target) {
    $parent=[IO.Path]::GetDirectoryName($target)
    [void][IO.Directory]::CreateDirectory($parent)
    if ($Action -eq 'Reset') {
        # A reset preserves the entire validated slot, including both lesson modes.
        [IO.Directory]::Move($source,$target)
    } else {
        # Publish only a complete slot. Directory.Move refuses an existing target.
        $stage=[IO.Path]::Combine($parent,'.pending-'+[guid]::NewGuid().ToString('N'))
        [void][IO.Directory]::CreateDirectory($stage)
        foreach ($file in $files) {
            $path=[IO.Path]::Combine($stage,$file.Name)
            $stream=[IO.File]::Open($path,'CreateNew','Write','None')
            try { $stream.Write($file.Data,0,$file.Data.Length) } finally { $stream.Dispose() }
            if ([Convert]::ToBase64String([IO.File]::ReadAllBytes($path)) -cne [Convert]::ToBase64String($file.Data)) {
                throw "Copy verification failed: $path"
            }
        }
        [IO.Directory]::Move($stage,$target)
    }
    Write-Host "EDEN_MINDLAB destination=$target"
}
Write-Host "EDEN_MINDLAB PASS action=$Action slot=$Slot name=$Name count=$($files.Count)"
