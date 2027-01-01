param([Parameter(Mandatory=$true)][string]$Exe,[string]$RunDir='D:\BuildTheEiffel\Saved\LumenQA\MineNetFinal')
$ErrorActionPreference='Stop'
$resolved=(Resolve-Path -LiteralPath $Exe).Path
if(-not $resolved.StartsWith('D:\BuildTheEiffel\Fertig\',[StringComparison]::OrdinalIgnoreCase)){throw 'Use only a staged Build the Eiffel test archive, not the installed user game.'}
$dir=[IO.Path]::GetFullPath($RunDir)
if(-not $dir.StartsWith('D:\BuildTheEiffel\Saved\LumenQA\',[StringComparison]::OrdinalIgnoreCase)){throw 'Use only an isolated QA directory.'}
if(netstat -ano -p udp | Select-String ':7777\s'){throw 'Game port 7777 occupied; leave existing game/session alone.'}
New-Item -ItemType Directory -Force -Path $dir | Out-Null
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss';$hostDir=Join-Path $dir "$stamp-host";$guestDir=Join-Path $dir "$stamp-guest"
New-Item -ItemType Directory -Path $hostDir,$guestDir | Out-Null
$hostLog=Join-Path $hostDir 'host.log';$guestLog=Join-Path $guestDir 'guest.log'
function StartQA([string]$mode,[string]$udir,[string]$log){
 $a="BuildTheEiffel -$mode -KzMineNetQA -nullrhi -NoSound -unattended -nosplash -userdir=`"$udir`" -abslog=`"$log`""
 $p=Start-Process -FilePath $resolved -ArgumentList $a -PassThru -WindowStyle Hidden; $null=$p.Handle;try{$p.PriorityClass='BelowNormal'}catch{};$p
}
$hostP=$null;$guestP=$null
try{
 $hostP=StartQA 'KzHost' $hostDir $hostLog
 Start-Sleep -Seconds 7
 $guestP=StartQA 'KzGast' $guestDir $guestLog
 if(-not $guestP.WaitForExit(170000)){throw 'Guest QA timed out'}
 if(-not $hostP.WaitForExit(170000)){throw 'Host QA timed out'}
 "HOST EXIT $($hostP.ExitCode) GUEST EXIT $($guestP.ExitCode)"
 $hr=Join-Path $hostDir 'Saved\MineNetHostQA.txt';$gr=Join-Path $guestDir 'Saved\MineNetGuestQA.txt'
 if(!(Test-Path -LiteralPath $hr) -or !(Test-Path -LiteralPath $gr)){throw 'Missing explicit QA result file. Exit codes alone are insufficient.'}
 $he=Get-Content -LiteralPath $hr -Raw;$ge=Get-Content -LiteralPath $gr -Raw;$he;$ge
 $hm=[regex]::Match([string]$he,'(?<!start_)hash=([0-9a-f]{8})');$gm=[regex]::Match([string]$ge,'(?<!start_)hash=([0-9a-f]{8})')
 if($hostP.ExitCode -ne 0 -or $guestP.ExitCode -ne 0 -or $he -notmatch 'FINAL PASS' -or $ge -notmatch 'FINAL PASS' -or !$hm.Success -or !$gm.Success -or $hm.Groups[1].Value -ne $gm.Groups[1].Value){throw 'Mining LAN regression failed. Inspect the isolated logs.'}
 $hs=[regex]::Match([string]$he,'start_hash=([0-9a-f]{8})');$gs=[regex]::Match([string]$ge,'start_hash=([0-9a-f]{8})')
 $hd=[regex]::Match([string]$he,'depth=([-0-9.]+)');$gd=[regex]::Match([string]$ge,'depth=([-0-9.]+)')
 if(!$hs.Success -or !$gs.Success -or $hs.Groups[1].Value -ne $gs.Groups[1].Value -or $hs.Groups[1].Value -eq $hm.Groups[1].Value -or !$hd.Success -or !$gd.Success -or [double]::Parse($hd.Groups[1].Value,[Globalization.CultureInfo]::InvariantCulture) -ge -3.0 -or $hd.Groups[1].Value -ne $gd.Groups[1].Value -or $ge -notmatch 'swings=4\b'){throw 'Initial/final terrain digest or four actual dig actions did not match.'}
 $hw=[regex]::Match([string]$he,'(?<!start_)werk=([0-9]+)');$gw=[regex]::Match([string]$ge,'(?<!start_)werk=([0-9]+)');$hws=[regex]::Match([string]$he,'werk_start=([0-9]+)');$gws=[regex]::Match([string]$ge,'werk_start=([0-9]+)');$hst=[regex]::Match([string]$he,'stock=([0-9.e+-]+)');$gst=[regex]::Match([string]$ge,'stock=([0-9.e+-]+)')
 if(!$hw.Success -or !$gw.Success -or !$hws.Success -or !$gws.Success -or $hw.Groups[1].Value -ne $gw.Groups[1].Value -or $hws.Groups[1].Value -ne $gws.Groups[1].Value -or $hw.Groups[1].Value -eq $hws.Groups[1].Value -or !$hst.Success -or !$gst.Success -or $hst.Groups[1].Value -ne $gst.Groups[1].Value -or [double]::Parse($hst.Groups[1].Value,[Globalization.CultureInfo]::InvariantCulture) -le 0){throw 'Authoritative workstation or warehouse stock did not match.'}
 $save=Join-Path $hostDir 'Saved\Pruefung\Turm1.txt'
 if(!(Test-Path -LiteralPath $save)){throw 'Missing isolated host save'}
 "KZMINENET MATCHING INITIAL HASH $($hs.Groups[1].Value) MATCHING FINAL HASH $($hm.Groups[1].Value) DEPTH $($hd.Groups[1].Value) FOUR DIGS FINAL PASS"
 "Isolated host save: $save"
 "Isolated results: $hr / $gr"
} finally {
 foreach($p in @($guestP,$hostP)){if($p -and !$p.HasExited){$p.Kill();$p.WaitForExit(5000)|Out-Null}}
}
