cd /d/BuildTheEiffel; F='-game -RenderOffscreen -ResX=1600 -ResY=900'
powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/bauen.ps1 | cut -c1-300 | tee Saved/bau13.txt; grep -q "BAU OK" Saved/bau13.txt || exit 1
bash Werkzeug/lauf.sh inhalte 400 'KZINHALTE|KZFEHLER|KZMODELL FEHLT|Python: Error|Fatal|Failed to compile' '-run=pythonscript -script=D:/BuildTheEiffel/Werkzeug/inhalte.py -AllowCommandletRendering -RenderOffscreen' | sort -u | cut -c1-250 | tail
( bash Werkzeug/lauf.sh tasten 240 'KZTASTEN|Fatal|Ensure cond|Assertion' "-KzTasten $F" | cut -c1-200 | head -34 ) > Saved/p1.txt &
bash Werkzeug/lauf.sh bilder 150 'KZBILDER|Fatal|Ensure cond|Assertion|FEHLT' "-KzBilder -KzNur=60,68,69,70,65,71,66,67 $F" | cut -c1-200 | tail -5
wait; cat Saved/p1.txt; grep "FEHLER\|FERTIG" Saved/Lauf/tasten.txt | cut -c30-200
cd Saved/Bilder; bash ../../Werkzeug/vier.sh D:/BuildTheEiffel/Saved/v13e.png 60_ente.png 68_fahren.png 69_haube.png 70_vorort.png;  bash ../../Werkzeug/vier.sh D:/BuildTheEiffel/Saved/v13f.png 65_pult.png 71_lift.png 66_kabine.png 67_last.png
