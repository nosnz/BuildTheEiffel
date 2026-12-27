cd /d/BuildTheEiffel; powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/bauen.ps1 | cut -c1-300 | tee Saved/bau13.txt; grep -q "BAU OK" Saved/bau13.txt || exit 1
( bash Werkzeug/lauf.sh host 150 'KZNETZ|Fatal|Ensure cond' '-game -KzHost -nullrhi' | cut -c1-300 | tail -4; ) & ( bash Werkzeug/lauf.sh gast 150 'KZNETZ|Fatal|Ensure cond' '-game -KzGast -nullrhi' | cut -c1-300 | tail -4 ) & wait
bash Werkzeug/lauf.sh auto_a 110 'Alter Stand|Alter|Result=|Error: Expected' '-ExecCmds="Automation RunTests Niete; Quit" -unattended -nullrhi -nosound' | cut -c1-260 | tail -14
powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/paket.ps1 | tee Saved/paket13.txt; grep -q "BUILD SUCCESSFUL" Saved/paket13.txt || exit 1
MSYS_NO_PATHCONV=1 "$LOCALAPPDATA/Programs/Inno Setup 7/ISCC.exe" /Q 'D:\BuildTheEiffel\Installer\BuildTheEiffel.iss'; ls -la Fertig
powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/pruefe_setup.ps1
