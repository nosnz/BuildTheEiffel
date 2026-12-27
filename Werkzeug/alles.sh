# Modelle neu bauen, Code bauen, Inhalte einlesen
cd /d/BuildTheEiffel; BL="/f/SteamLibrary/steamapps/common/Blender/blender.exe"; F='LEUTE|PARIS|FERTIG|HAEUSER|GERAETE|BODEN|KARTE|FERN|NATUR|Error|line '
for m in ${1:-leute paris stadt geraete fein vorort lift kabine}; do "$BL" -b --python-exit-code 1 -P Modelle/$m.py 2>&1 | grep -E "$F" | cut -c1-260 & done; powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/bauen.ps1 | cut -c1-260 & wait
bash Werkzeug/lauf.sh inhalte 560 'KZINHALTE|KZFEHLER|KZMODELL FEHLT|Python: Error|Fatal|Failed to compile|Material.*rror' '-run=pythonscript -script=D:/BuildTheEiffel/Werkzeug/inhalte.py -AllowCommandletRendering -RenderOffscreen' | sort -u | tail -20
