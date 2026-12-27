cd /d/BuildTheEiffel; powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/bauen.ps1 | cut -c1-300 | tee Saved/bau13.txt; grep -q "BAU OK" Saved/bau13.txt || exit 1
( bash Werkzeug/lauf.sh lauf 260 'KZLAUF|Fatal|Ensure cond' '-game -KzLauf -benchmark -fps=15 -nullrhi' > Saved/p2.txt ) & ( bash Werkzeug/lauf.sh auto_a 150 'Alter Stand|Result=|Error: Expected' '-ExecCmds="Automation RunTests Niete; Quit" -unattended -nullrhi -nosound' | cut -c1-200 | tail -9 ) & wait
grep "KZLAUF" Saved/p2.txt | sed 's/.*KZLAUF//' | tail -9 | cut -c1-240
bash Werkzeug/fertig13b.sh | grep -v "\.png"
