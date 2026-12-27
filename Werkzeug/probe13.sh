# Bau und alle Laufpruefungen, hoechstens zwei gleichzeitig
cd /d/BuildTheEiffel; F='-game -RenderOffscreen -ResX=1600 -ResY=900'
powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/bauen.ps1 | cut -c1-300 | tee Saved/bau13.txt; grep -q "BAU OK" Saved/bau13.txt || exit 1
[ "$1" = bau ] && exit
( bash Werkzeug/lauf.sh tasten 200 'KZTASTEN|Fatal|Ensure cond|Assertion' "-KzTasten $F" | grep -v "ok  " | cut -c1-200 | tail -30
  bash Werkzeug/lauf.sh bilder 150 'KZBILDER|Fatal|Ensure cond|Assertion|FEHLT' "-KzBilder -KzNur=61,62,63,64,66,67 $F" | cut -c1-200 | tail ) > Saved/p1.txt &
( bash Werkzeug/lauf.sh lauf 260 'KZLAUF|Fatal|Ensure cond|Assertion' '-game -KzLauf -benchmark -fps=15 -nullrhi' | cut -c1-260 | tail -34 ) > Saved/p2.txt &
wait; cat Saved/p1.txt Saved/p2.txt
( bash Werkzeug/lauf.sh host 170 'KZNETZ|Fatal|Ensure cond' '-game -KzHost -nullrhi' | cut -c1-330 ) & ( bash Werkzeug/lauf.sh gast 170 'KZNETZ|Fatal|Ensure cond' '-game -KzGast -nullrhi' | cut -c1-330 ) & wait
cd Saved/Bilder; bash ../../Werkzeug/vier.sh D:/BuildTheEiffel/Saved/v13d.png 62_garten.png 63_erz.png 66_kabine.png 67_last.png
