cd /d/BuildTheEiffel; F='-game -RenderOffscreen'
powershell -NoProfile -ExecutionPolicy Bypass -File Werkzeug/bauen.ps1 | cut -c1-300 | tee Saved/bau13.txt; grep -q "BAU OK" Saved/bau13.txt || exit 1
( bash Werkzeug/lauf.sh tasten 200 'KZTASTEN|Fatal|Ensure cond|Assertion' "-KzTasten $F -ResX=1280 -ResY=720" | grep -v "ok  " | cut -c1-200 | tail -30 > Saved/p1.txt; bash Werkzeug/balance.sh "" d > Saved/bd.txt ) &
bash Werkzeug/lauf.sh film 580 'KZFILM|Fatal|Ensure cond|Assertion' "-KzFilm -benchmark -fps=30 $F -ResX=1280 -ResY=720 -ForceRes" | cut -c1-200 | tail -5
wait; cat Saved/p1.txt; grep -E "Turm|Expected|Success" Saved/bd.txt | cut -c1-130; N=$(grep -oE "KZFILM FERTIG [0-9]+" Saved/Lauf/film.txt | grep -oE "[0-9]+"); echo Bilder $N
ffmpeg -y -v error -framerate 30 -i Saved/Film/f%05d.png -frames:v $(( (N/90+19)/20 )) -vf "select='lt(n,$N)*not(mod(n,90))',scale=384:-1,tile=5x4" -fps_mode passthrough Saved/film_%d.png; ls Saved/film_*.png
