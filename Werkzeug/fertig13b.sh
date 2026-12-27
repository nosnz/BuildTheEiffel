cd /d/BuildTheEiffel
powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/paket.ps1 | grep -E "BUILD|rror" | tee Saved/paket13.txt; grep -q "BUILD SUCCESSFUL" Saved/paket13.txt || exit 1
E=Fertig/Neu/Windows/BuildTheEiffel/Binaries/Win64/BuildTheEiffel-Win64-Shipping.exe
timeout 200 $E BuildTheEiffel -nosound -unattended -RenderOffscreen -ResX=1280 -ResY=720 -windowed -KzBilder -KzNur=17,18,19,65; c=$?; echo "Gepackt Code $c"; [ $c = 0 ] || exit 2
MSYS_NO_PATHCONV=1 "$LOCALAPPDATA/Programs/Inno Setup 7/ISCC.exe" /Q 'D:\BuildTheEiffel\Installer\BuildTheEiffel.iss' || exit 3
powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/pruefe_setup.ps1 | grep -E "Code|HAENGER|FEHLT|Spielst"
ls -la --time-style=+%H:%M Fertig/*.exe "$LOCALAPPDATA/BuildTheEiffel/Saved/Bilder" | tail -80
