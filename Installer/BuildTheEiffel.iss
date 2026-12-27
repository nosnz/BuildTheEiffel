#define Fassung "1.5"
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
OutputDir=D:\BuildTheEiffel\Fertig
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
[Tasks]
Name: "desktop"; Description: "Symbol auf dem Desktop anlegen"
[InstallDelete]
Type: filesandordirs; Name: "{app}\BuildTheEiffel"
Type: filesandordirs; Name: "{app}\Engine"
[Files]
Source: "D:\BuildTheEiffel\Fertig\Windows\*"; DestDir: "{app}"; Excludes: "*.pdb,Manifest_*.txt"; Flags: ignoreversion recursesubdirs createallsubdirs
[Icons]
Name: "{autoprograms}\Build the Eiffel"; Filename: "{app}\BuildTheEiffel.exe"
Name: "{autodesktop}\Build the Eiffel"; Filename: "{app}\BuildTheEiffel.exe"; Tasks: desktop
[Run]
Filename: "{app}\BuildTheEiffel.exe"; Description: "Build the Eiffel starten"; Flags: nowait postinstall skipifsilent
