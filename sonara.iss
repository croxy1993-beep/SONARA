[Setup]
AppName=Sonara
AppVersion={#AppVersion}
DefaultDirName={localappdata}\Programs\Sonara
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
SetupIconFile=..\assets\sonara.ico
UninstallDisplayIcon={app}\Sonara.exe
OutputDir=..\out
OutputBaseFilename=Sonara-Setup-{#AppVersion}-x64
[Files]
Source: "..\dist\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
[Icons]
Name: "{autoprograms}\Sonara"; Filename: "{app}\Sonara.exe"
[Run]
Filename: "{app}\Sonara.exe"; Flags: nowait postinstall skipifsilent
