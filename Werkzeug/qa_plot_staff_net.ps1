param([Parameter(Mandatory=$true)][string]$Exe,[string]$RunDir='D:\BuildTheEiffel\Saved\LumenQA\PlotStaffNet')
$ErrorActionPreference='Stop'
$resolved=(Resolve-Path -LiteralPath $Exe).Path
if(-not $resolved.StartsWith('D:\BuildTheEiffel\Fertig\',[StringComparison]::OrdinalIgnoreCase)){throw 'Use only staged test archive; never installed game.'}
$dir=[IO.Path]::GetFullPath($RunDir)
if(-not $dir.StartsWith('D:\BuildTheEiffel\Saved\LumenQA\',[StringComparison]::OrdinalIgnoreCase)){throw 'Use only isolated QA directory.'}
if(netstat -ano -p udp | Select-String ':7777\s'){throw 'Game port 7777 occupied; leave existing game/session alone.'}
New-Item -ItemType Directory -Force -Path $dir | Out-Null
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss';$hostDir=Join-Path $dir "$stamp-host";$guestDir=Join-Path $dir "$stamp-guest"
New-Item -ItemType Directory -Path $hostDir,$guestDir | Out-Null
function StartQA([string]$mode,[string]$udir){
 $log=Join-Path $udir "$mode.log"
 $a="BuildTheEiffel -$mode -KzPlotStaffNetQA -nullrhi -NoSound -unattended -nosplash -userdir=`"$udir`" -abslog=`"$log`""
 $p=Start-Process -FilePath $resolved -ArgumentList $a -PassThru -WindowStyle Hidden; $null=$p.Handle;try{$p.PriorityClass='BelowNormal'}catch{};$p
}
$hostP=$null;$guestP=$null
try{
 $hostP=StartQA 'KzHost' $hostDir;Start-Sleep -Seconds 7;$guestP=StartQA 'KzGast' $guestDir
 if(-not $guestP.WaitForExit(170000)){throw 'Guest timed out'}
 if(-not $hostP.WaitForExit(170000)){throw 'Host timed out'}
 $hr=Join-Path $hostDir 'Saved\PlotStaffHostQA.txt';$gr=Join-Path $guestDir 'Saved\PlotStaffGuestQA.txt'
 if(!(Test-Path -LiteralPath $hr) -or !(Test-Path -LiteralPath $gr)){throw 'Explicit result files missing'}
 $he=Get-Content -LiteralPath $hr -Raw;$ge=Get-Content -LiteralPath $gr -Raw;$he;$ge
 if($hostP.ExitCode -ne 0 -or $guestP.ExitCode -ne 0 -or $he -notmatch 'plot=1 owned=2 staff=1 job=0 checks=5.*FINAL PASS' -or $ge -notmatch 'plot=1 owned=2 staff=1 job=0 checks=5.*FINAL PASS'){throw 'Plot/staff LAN regression failed. Inspect isolated logs.'}
 "KZPLOTSTAFFNET two actual peers, re-entry and reservation + staff recipe FINAL PASS"
 "Isolated results: $hr / $gr"
} finally {foreach($p in @($guestP,$hostP)){if($p -and !$p.HasExited){$p.Kill();$p.WaitForExit(5000)|Out-Null}}}
