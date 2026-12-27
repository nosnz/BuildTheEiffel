cd /d/BuildTheEiffel; bash Werkzeug/lauf.sh bilder 170 'KZFEHLER|Error: |Fatal|Ensure' '-game -RenderOffscreen -ResX=1920 -ResY=1080 -KzBilder' | sort -u | cut -c1-220 | tail
BL="/f/SteamLibrary/steamapps/common/Blender/blender.exe"; P=D:/BuildTheEiffel/Saved
bl(){ z=$1; shift; "$BL" -b -P Werkzeug/blatt.py -- $P/$z 2 960 $(for i in $*; do ls $P/Bilder/${i}_*.png; done) 2>&1 | grep -i error; }
bl b1.png 35 36 37 23 05 20 & bl b2.png 04 24 38 33 10 21 & wait
