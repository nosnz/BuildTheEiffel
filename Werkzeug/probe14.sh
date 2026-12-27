# Bau, Einlesen und alle Pruefungen fuer 1.4, hoechstens zwei zugleich
cd /d/BuildTheEiffel; F='-game -RenderOffscreen -ResX=1600 -ResY=900'; Fe='Fatal|Ensure cond|Assertion'
powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/bauen.ps1 | cut -c1-300 | tee Saved/bau13.txt; grep -q "BAU OK" Saved/bau13.txt || exit 1
[ "$1" = nur ] || bash Werkzeug/lauf.sh inhalte 400 'KZINHALTE|KZFEHLER|KZMODELL FEHLT|Python: Error|Fatal|Failed to compile' '-run=pythonscript -script=D:/BuildTheEiffel/Werkzeug/inhalte.py -AllowCommandletRendering -RenderOffscreen' | sort -u | cut -c1-250 | tail
( bash Werkzeug/lauf.sh tasten 260 "KZTASTEN|$Fe" "-KzTasten $F" | grep -v "ok  " | cut -c1-200 | tail -30; bash Werkzeug/balance.sh "" d | grep -E "Turm|Schacht|Masch|Expected|Success|Fail" | cut -c1-150 ) > Saved/p1.txt &
( bash Werkzeug/lauf.sh bilder 200 "KZBILDER|$Fe|FEHLT" "-KzBilder -KzNur=60,68,63,72,73,74,75,76 $F" | cut -c1-200 | tail -5; bash Werkzeug/lauf.sh lauf 260 "KZLAUF|$Fe" '-game -KzLauf -benchmark -fps=15 -nullrhi' | cut -c1-220 | tail -5 ) > Saved/p2.txt &
wait; cat Saved/p1.txt Saved/p2.txt
( bash Werkzeug/lauf.sh host 170 "KZNETZ|$Fe" '-game -KzHost -nullrhi' | cut -c1-330 | tail -2 ) & ( bash Werkzeug/lauf.sh gast 170 "KZNETZ|$Fe" '-game -KzGast -nullrhi' | cut -c1-330 | tail -3 ) & wait
cd Saved/Bilder; bash ../../Werkzeug/vier.sh D:/BuildTheEiffel/Saved/v14a.png 72_schacht.png 73_tief.png 74_hoch.png 63_erz.png; bash ../../Werkzeug/vier.sh D:/BuildTheEiffel/Saved/v14b.png 68_fahren.png 60_ente.png 75_kurve.png 76_kurve2.png
