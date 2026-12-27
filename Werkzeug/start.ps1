# Ein unsichtbarer Lauf ohne Ton: KZARG="<Argumente>" start.ps1 <Name> <Sekunden> <Suchmuster>
param([string]$Name,[int]$Sek,[string]$Muster)
$Arg=$env:KZARG
$x='D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'; $p='D:\BuildTheEiffel\BuildTheEiffel.uproject'; $o='D:\BuildTheEiffel\Saved\Lauf'; New-Item -ItemType Directory -Force $o | Out-Null
$q=Start-Process $x -ArgumentList "$p $Arg -unattended -nosound -nosplash -stdout -abslog=$o\$Name.log" -WindowStyle Hidden -PassThru -RedirectStandardOutput "$o\$Name.txt" -RedirectStandardError "$o\$Name.err"; $null=$q.Handle; try{$q.PriorityClass='BelowNormal'}catch{}
if(-not $q.WaitForExit($Sek*1000)){ "ZEIT ABGELAUFEN $Name"; $q.Kill() } else { "$Name Ende $($q.ExitCode)" }
Select-String -Path "$o\$Name.txt" -Pattern $Muster | Select-Object -Last 60 | ForEach-Object { $l=$_.Line -replace '^\[[^\]]*\]\[[^\]]*\]',''; $l.Substring(0,[Math]::Min(230,$l.Length)) }
