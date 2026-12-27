# Installiert unsichtbar in einen Pruefordner, laesst die installierte Fassung laufen (Bilder sowie Gastgeber und Gast) und entfernt sie wieder
$z='D:\BuildTheEiffel\Saved\Probe'; $s=Start-Process 'D:\BuildTheEiffel\Fertig\BuildTheEiffel-Setup.exe' "/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /CURRENTUSER /NOICONS /TASKS=`"`" /DIR=`"$z`"" -PassThru -Wait; "Setup Code $($s.ExitCode)"
$e="$z\BuildTheEiffel\Binaries\Win64\BuildTheEiffel-Win64-Shipping.exe"; if(-not(Test-Path $e)){'EXE FEHLT'; exit 1}
function Los($a){ $q=Start-Process $e -ArgumentList "BuildTheEiffel -nosound -unattended $a" -PassThru -WindowStyle Hidden; $null=$q.Handle; try{$q.PriorityClass='BelowNormal'}catch{}; $q }
function Warte($q,$n,$t){ if($q.WaitForExit($t*1000)){"$n Code $($q.ExitCode)"}else{"HAENGER $n"; $q.Kill()} }
$b=Los '-RenderOffscreen -ResX=1920 -ResY=1080 -windowed -KzBilder'; Warte $b 'Bilder' 300
$h=Los '-nullrhi -KzHost'; $g=Los '-nullrhi -KzGast'; Warte $h 'Gastgeber' 110; Warte $g 'Gast' 60
Get-ChildItem "$env:LOCALAPPDATA\BuildTheEiffel" -Recurse -File -ErrorAction SilentlyContinue | Where-Object { $_.Extension -ne '.png' } | ForEach-Object { "$($_.FullName) $($_.Length)" } | Select-Object -First 20
$u=Start-Process "$z\unins000.exe" '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' -PassThru -Wait; Start-Sleep 3; "Entfernt Code $($u.ExitCode), Ordner noch da: $(Test-Path $z)"
