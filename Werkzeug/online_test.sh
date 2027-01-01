#!/usr/bin/env bash
# EOS-Test mit zwei verschiedenen PCs bzw. Windows-Benutzerprofilen.
set -u
cd /d/BuildTheEiffel || exit 1
if [ ! -s Saved/Online/online.txt ] && [ ! -s Online.txt ] && [ ! -s Content/Online/online.txt ]; then
  echo "EOS-Zugangsdaten fehlen (siehe Werkzeug/ONLINE.md)."
  exit 1
fi
Fe='Fatal|Ensure cond|Assertion|KZNETZ|KZONLINE|LogEOSSDK: (Error|Warning)'
case "${1:-}" in
  host)
    # code.txt is a generated QA rendezvous file; keep ordinary save slots untouched.
    mkdir -p Saved
    : > Saved/code.txt
    bash Werkzeug/lauf.sh ohost 190 "$Fe" '-game -KzHost -KzOnline -nullrhi' > Saved/o1.txt &
    pid=$!
    for i in $(seq 100); do
      [ -s Saved/code.txt ] && break
      kill -0 "$pid" 2>/dev/null || break
      sleep 1
    done
    if [ -s Saved/code.txt ]; then
      printf 'Code fuer den zweiten PC: '; cat Saved/code.txt; echo
    else
      echo "Kein EOS-Code erhalten; Anmeldung/Host-Log pruefen."
    fi
    wait "$pid"
    grep -hE 'KZNETZ|KZONLINE|Fatal|Assertion' Saved/o1.txt | tail -20
    ;;
  gast)
    Code="${2:-}"
    Code="${Code^^}"; Code="${Code// /}"; Code="${Code//-/}"
    if [[ ! "$Code" =~ ^[ABCDEFGHJKMNPQRSTUVWXYZ23456789]{6}$ ]]; then
      echo 'Bitte den 6-stelligen Code vom Gastgeber angeben.'
      exit 2
    fi
    mkdir -p Saved
    printf '%s' "$Code" > Saved/code.txt
    bash Werkzeug/lauf.sh ogast 170 "$Fe" '-game -KzGast -KzOnline -nullrhi' > Saved/o2.txt
    grep -hE 'KZNETZ|KZONLINE|Fatal|Assertion' Saved/o2.txt | tail -20
    ;;
  *)
    echo 'Auf PC 1: bash Werkzeug/online_test.sh host'
    echo 'Auf PC 2: bash Werkzeug/online_test.sh gast <Code>'
    echo 'Zwei echte getrennte Benutzerprofile/Geraete verwenden, moeglichst verschiedene Netzwerke.'
    exit 2
    ;;
esac
