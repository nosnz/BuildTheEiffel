#define Fassung "1.19"
[Setup]
AppId={{5E0B6E4C-8E0D-4B2B-9C55-1889330A0705}
AppName=Build the Eiffel
AppVersion={#Fassung}
AppVerName=Build the Eiffel {#Fassung}
DefaultDirName={autopf}\Build the Eiffel
DefaultGroupName=Build the Eiffel
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=D:\BuildTheEiffel\Fertig\GitHub-1.19
OutputBaseFilename=BuildTheEiffel-Setup
SetupIconFile=D:\BuildTheEiffel\Build\Windows\Application.ico
UninstallDisplayIcon={app}\BuildTheEiffel.exe
UninstallDisplayName=Build the Eiffel
Compression=lzma2/fast
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
[Languages]
Name: "de"; MessagesFile: "compiler:Languages\German.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"
[CustomMessages]
de.Symbol=Symbol auf dem Desktop anlegen
en.Symbol=Create a desktop icon
de.Start=Build the Eiffel starten
en.Start=Start Build the Eiffel
de.VCRuntime=Microsoft Visual C++ Laufzeit installieren (optional)
en.VCRuntime=Install Microsoft Visual C++ runtime (optional)
[Tasks]
Name: "desktop"; Description: "{cm:Symbol}"
[InstallDelete]
Type: filesandordirs; Name: "{app}\BuildTheEiffel"
Type: filesandordirs; Name: "{app}\Engine"
[Files]
Source: "D:\BuildTheEiffel\Fertig\Oeffentlich\Windows\*"; DestDir: "{app}"; Excludes: "*.pdb,Manifest_*.txt"; Flags: ignoreversion recursesubdirs createallsubdirs
[Icons]
Name: "{autoprograms}\Build the Eiffel"; Filename: "{app}\BuildTheEiffel.exe"
Name: "{autodesktop}\Build the Eiffel"; Filename: "{app}\BuildTheEiffel.exe"; Tasks: desktop
[Run]
Filename: "{app}\Prerequisites\vc_redist.x64.exe"; Parameters: "/install /passive /norestart"; Description: "{cm:VCRuntime}"; Verb: "runas"; Flags: shellexec postinstall skipifsilent unchecked waituntilterminated
Filename: "{app}\BuildTheEiffel.exe"; Description: "{cm:Start}"; Flags: nowait postinstall skipifsilent
