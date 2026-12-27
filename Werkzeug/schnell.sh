# Nur bauen und einlesen, damit der neue Stand gestartet werden kann
cd /d/BuildTheEiffel; while tasklist | grep -qi "dotnet.exe"; do sleep 3; done
powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/bauen.ps1 | cut -c1-300 | tee Saved/bau13.txt; grep -q "BAU OK" Saved/bau13.txt || exit 1
bash Werkzeug/lauf.sh inhalte 400 'KZINHALTE|KZFEHLER|KZMODELL FEHLT|Python: Error|Fatal|Failed to compile' '-run=pythonscript -script=D:/BuildTheEiffel/Werkzeug/inhalte.py -AllowCommandletRendering -RenderOffscreen' | sort -u | cut -c1-250 | tail
