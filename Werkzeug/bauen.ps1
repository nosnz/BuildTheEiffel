# Baut die Editor-Fassung, niedrige Prioritaet, ohne Fenster
(Get-Process -Id $PID).PriorityClass='BelowNormal'; $u='D:\Epic Games\UE_5.9\Engine'
$b=& "$u\Build\BatchFiles\Build.bat" BuildTheEiffelEditor Win64 Development "-Project=D:\BuildTheEiffel\BuildTheEiffel.uproject" -WaitMutex -NoUBA -MaxParallelActions=6
if($LASTEXITCODE -ne 0){ $b | Select-String ': error|: fatal|fehler' | Select-Object -Unique -First 40 | ForEach-Object { $l=$_.Line -replace '^.*\\Source\\Niete\\',''; $l.Substring(0,[Math]::Min(300,$l.Length)) }; 'BAU FEHLGESCHLAGEN'; $b | Select-Object -Last 4; exit 1 }; 'BAU OK'
