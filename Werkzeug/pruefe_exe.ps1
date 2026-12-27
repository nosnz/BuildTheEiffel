# Startet eine fertige Exe unsichtbar und ohne Ton: pruefe_exe.ps1 <Ordner> ; KZARG = KzBilder oder KzLauf
param([string]$Ordner='D:\BuildTheEiffel\Fertig\Windows',[int]$Sek=150)
$e="$Ordner\BuildTheEiffel\Binaries\Win64\BuildTheEiffel-Win64-Shipping.exe"; $b="$env:LOCALAPPDATA\BuildTheEiffel\Saved"; $t0=Get-Date; $zusatz= if($env:KZARG -eq 'KzLauf'){'-nullrhi -benchmark -fps=20'}else{'-RenderOffscreen'}
$q=Start-Process $e -ArgumentList "BuildTheEiffel $zusatz -nosound -unattended -ResX=1920 -ResY=1080 -windowed -$env:KZARG" -PassThru -WindowStyle Hidden; $null=$q.Handle; try{$q.PriorityClass='BelowNormal'}catch{}
if($q.WaitForExit($Sek*1000)){ "$env:KZARG beendet, Code $($q.ExitCode), $([Math]::Round(((Get-Date)-$t0).TotalSeconds)) s" } else { "HAENGER $env:KZARG"; $q.Kill() }
Get-ChildItem $b -Recurse -File -ErrorAction SilentlyContinue | Where-Object { $_.LastWriteTime -gt $t0 } | ForEach-Object { "$($_.FullName.Substring($b.Length)) $($_.Length)" }
