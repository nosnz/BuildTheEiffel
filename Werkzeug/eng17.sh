# Tastentest auf Deutsch und Bilder auf Englisch: eng17.sh Bildnummern
cd /d/BuildTheEiffel; F='-game -RenderOffscreen -ResX=1600 -ResY=900'; Fe='Fatal|Ensure cond|Assertion'
( bash Werkzeug/lauf.sh tasten 300 "KZTASTEN|$Fe" "-KzTasten $F" > Saved/p1.txt; grep -E "FEHLER|FERTIG|$Fe" Saved/p1.txt | cut -c1-200 ) &
( bash Werkzeug/lauf.sh bilder 280 "KZBILDER|KZSPRACHE|$Fe" "-KzBilder -KzEnglisch -KzNur=$1 $F" > Saved/p2.txt; grep -v "Kommando\|CsvProf" Saved/p2.txt | cut -c1-220 | sort -u | head -80 ) & wait
