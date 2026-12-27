# Bauen, kurz nachpruefen, packen, Installer bauen und testen
cd /d/BuildTheEiffel; F='-game -RenderOffscreen -ResX=1600 -ResY=900'; Fe='Fatal|Ensure cond|Assertion'
powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/bauen.ps1 | cut -c1-300 | tee Saved/bau13.txt; grep -q "BAU OK" Saved/bau13.txt || exit 1
( bash Werkzeug/lauf.sh tasten 260 "KZTASTEN|$Fe" "-KzTasten $F" > Saved/p1.txt ) & ( bash Werkzeug/lauf.sh bilder 120 "KZBILDER|$Fe" "-KzBilder -KzNur=66,78,83 $F" | cut -c1-150 | tail -3; bash Werkzeug/lauf.sh auto_a 150 'Alter Stand|Result=|Error: Expected' '-ExecCmds="Automation RunTests Niete; Quit" -unattended -nullrhi -nosound' | cut -c1-160 | tail -9 ) & wait
grep -E "FEHLER|FERTIG|$Fe" Saved/p1.txt; grep -q "FERTIG Fehler 0" Saved/p1.txt || exit 4
bash Werkzeug/fertig13b.sh | grep -v "\.png"
