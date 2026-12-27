# Erstellt die startbare Fassung in D:\BuildTheEiffel\Fertig, ohne Fenster und mit niedriger Prioritaet
(Get-Process -Id $PID).PriorityClass='BelowNormal'
$r=& 'D:\Epic Games\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat' BuildCookRun '-project=D:\BuildTheEiffel\BuildTheEiffel.uproject' -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -archive '-archivedirectory=D:\BuildTheEiffel\Fertig\Neu' -nodebuginfo -NoCompileEditor -utf8output -unattended -nodebuginfo -MaxParallelActions=6
$c=$LASTEXITCODE; $r | Select-String 'ERROR:|error C|LogCook: Error|BUILD SUCCESSFUL|BUILD FAILED' | Select-Object -Last 25 | ForEach-Object { $l=$_.Line; $l.Substring(0,[Math]::Min(260,$l.Length)) }; "Ende $c"
Get-ChildItem 'D:\BuildTheEiffel\Fertig' -Recurse -Filter *.exe | Select-Object FullName,Length | Format-List
