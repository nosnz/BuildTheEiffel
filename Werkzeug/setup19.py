# Schreibt die Installer-Vorlagen 1.19: echte Fassung und Testfassung mit eigener Kennung (veraendert keine vorhandene Installation)
import os
V='1.19'; Z=r'D:\BuildTheEiffel\Fertig\Lumen-1.19-20270101'; A=r'D:\BuildTheEiffel\Fertig\Lumen-1.18.3-20261231'
t=open(A+r'\BuildTheEiffel-1.18.3.iss',encoding='utf-8-sig').read().replace(A,Z).replace('1.18.3',V); assert '1.18.3' not in t
os.makedirs(Z,exist_ok=True); open(Z+rf'\BuildTheEiffel-{V}.iss','w',encoding='utf-8-sig').write(t)
q=t.replace('5E0B6E4C-8E0D-4B2B-9C55-1889330A0705','5E0B6E4C-8E0D-4B2B-9C55-18893300TEST').replace('OutputDir='+Z,r'OutputDir=D:\BuildTheEiffel\Saved\V19').replace(f'{V}-Setup',f'{V}-Test').replace('UninstallDisplayName=Build the Eiffel','UninstallDisplayName=Build the Eiffel Test').replace('CloseApplications=yes','CloseApplications=no')
assert q.count('TEST')==1; open(r'D:\BuildTheEiffel\Saved\V19\test.iss','w',encoding='utf-8-sig').write(q)
