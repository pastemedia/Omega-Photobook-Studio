[Setup]
AppId=OmegaPhotobookStudio
AppName=Omega Photobook Studio
AppPublisher=Omega Offset Printers
AppVersion={#StudioVersion}
VersionInfoVersion={#StudioVersion}.0
DefaultDirName={localappdata}\Programs\Omega Photobook Studio
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
UninstallDisplayIcon={app}\OmegaPhotobookStudio.exe
OutputDir=..\installer
OutputBaseFilename=Omega-Photobook-Studio-{#StudioVersion}-x64-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
RestartApplications=no

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked

[Files]
Source: "..\stage\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\Omega Photobook Studio"; Filename: "{app}\OmegaPhotobookStudio.exe"
Name: "{autodesktop}\Omega Photobook Studio"; Filename: "{app}\OmegaPhotobookStudio.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\OmegaPhotobookStudio.exe"; Description: "Open Omega Photobook Studio"; Flags: nowait postinstall skipifsilent
