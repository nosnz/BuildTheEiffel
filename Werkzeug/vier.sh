# vier.sh Ziel.png a.png b.png c.png d.png : vier Spielbilder nebeneinander
o=$1; shift; a=(); for i in "$@"; do a+=(-i "$i"); done
ffmpeg -y -v error "${a[@]}" -filter_complex "[0]scale=960:540[a];[1]scale=960:540[b];[2]scale=960:540[c];[3]scale=960:540[d];[a][b][c][d]xstack=inputs=4:layout=0_0|960_0|0_540|960_540" -frames:v 1 "$o"
