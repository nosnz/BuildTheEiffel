# bauen, einlesen, ausgewaehlte Bilder machen: bild17.sh 89,90
cd /d/BuildTheEiffel; bash Werkzeug/schnell.sh || exit 1; grep -q "BAU OK" Saved/bau13.txt || exit 1
bash Werkzeug/lauf.sh bilder 150 "KZBILDER|KZTON|KZSPRACHE|Fatal|Ensure cond|Assertion" "-KzBilder -KzNur=$1 -game -RenderOffscreen -ResX=1600 -ResY=900" | cut -c1-170 | tail -14
