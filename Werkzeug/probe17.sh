# Alle Pruefungen fuer 1.7, hoechstens zwei zugleich
cd /d/BuildTheEiffel; F='-game -RenderOffscreen -ResX=1600 -ResY=900'; Fe='Fatal|Ensure cond|Assertion'
( bash Werkzeug/lauf.sh tasten 320 "KZTASTEN|$Fe" "-KzTasten $F" > Saved/p1.txt; echo "Tasten: $(grep -c 'ok  ' Saved/p1.txt) ok"; grep -E "FEHLER|FERTIG|$Fe" Saved/p1.txt | cut -c1-200
  bash Werkzeug/lauf.sh auto_a 240 'KZBALANCE (min|Turm|[0-9]+ Masch)|Result=|Error: Expected|Alter Stand' '-ExecCmds="Automation RunTests Niete; Quit" -unattended -nullrhi -nosound' > Saved/p3.txt; grep -E "Turm|Masch|Schacht|Result|Expected|Alter" Saved/p3.txt | cut -c15-170 | tail -60 ) > Saved/a17.txt &
( bash Werkzeug/lauf.sh bilder 260 "KZBILDER FERTIG|KZSPRACHE|$Fe" "-KzBilder -KzEnglisch -KzNur=97,98,99,01,03,20,34,42,44,45,61,62,68,66,77,83,85,86,89,91,92,93,51,52,53,54,56,18,19,12 $F" > Saved/p2.txt; grep -o "FEHLT.*\|Fatal.*\|FERTIG" Saved/p2.txt | cut -c1-160 | sort -u
  bash Werkzeug/lauf.sh lauf 260 "KZLAUF|$Fe" '-game -KzLauf -benchmark -fps=15 -nullrhi' | cut -c1-230 | tail -6 ) > Saved/b17.txt & wait
cat Saved/a17.txt Saved/b17.txt
( bash Werkzeug/lauf.sh host 170 "KZNETZ|$Fe" '-game -KzHost -nullrhi' | cut -c1-330 | tail -2 ) & ( bash Werkzeug/lauf.sh gast 170 "KZNETZ|$Fe" '-game -KzGast -nullrhi' | cut -c1-330 | tail -3 ) & wait
