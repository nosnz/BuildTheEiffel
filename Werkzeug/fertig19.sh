# 1.9 packen: legt die Epic-Daten mit ins Spiel und prueft den Installer
cd /d/BuildTheEiffel; [ -s Online.txt ] || { echo "Online.txt fehlt"; exit 4; }
mkdir -p Content/Online; cp Online.txt Content/Online/online.txt; bash Werkzeug/fertig16.sh
