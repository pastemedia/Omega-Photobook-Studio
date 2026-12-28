[Setup]
AppId={{8F3B4D2E-9A1C-4E7B-B5D6-2C8E4F1A0922}
AppName=Omega Photobook Studio
AppPublisher=Omega Offset Printers
AppPublisherURL=https://github.com/pastemedia/Omega-Photobook-Studio
AppSupportURL=https://github.com/pastemedia/Omega-Photobook-Studio/issues
AppUpdatesURL=https://github.com/pastemedia/Omega-Photobook-Studio/releases
AppCopyright=Copyright (c) 2026 Omega Offset Printers / Author: POD Manipur
AppVersion={#StudioVersion}
VersionInfoVersion={#StudioVersion}.0
VersionInfoCompany=Omega Offset Printers
VersionInfoDescription=Omega Photobook Studio Installer
VersionInfoProductName=Omega Photobook Studio
DefaultDirName={localappdata}\Programs\Omega Photobook Studio
DisableWelcomePage=no
DisableDirPage=no
DisableReadyPage=no
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
ChangesAssociations=yes
SetupIconFile=..\assets\app_icon.ico
UninstallDisplayIcon={app}\OmegaPhotobookStudio.exe
WizardStyle=modern
WizardImageFile=..\assets\wizard_sidebar.bmp
WizardSmallImageFile=..\assets\wizard_small.bmp
LicenseFile=..\LICENSE
InfoBeforeFile=..\packaging\INSTALL_INFO.txt
OutputDir=..\installer
OutputBaseFilename=Omega-Photobook-Studio-{#StudioVersion}-x64-Setup
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
RestartApplications=no

[Tasks]
Name: "desktopicon"; Description: "Create a &desktop shortcut"; GroupDescription: "Additional icons:"
Name: "assoc"; Description: "Associate .ophoto and .otemplate files with Omega Photobook Studio"; GroupDescription: "File associations:"

[Files]
Source: "..\stage\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\Omega Photobook Studio"; Filename: "{app}\OmegaPhotobookStudio.exe"; Comment: "Offline wedding & photobook designer"
Name: "{autodesktop}\Omega Photobook Studio"; Filename: "{app}\OmegaPhotobookStudio.exe"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\Classes\.ophoto"; ValueType: string; ValueName: ""; ValueData: "OmegaPhotobookStudio.Album"; Flags: uninsdeletevalue; Tasks: assoc
Root: HKCU; Subkey: "Software\Classes\.otemplate"; ValueType: string; ValueName: ""; ValueData: "OmegaPhotobookStudio.Template"; Flags: uninsdeletevalue; Tasks: assoc
Root: HKCU; Subkey: "Software\Classes\OmegaPhotobookStudio.Album"; ValueType: string; ValueName: ""; ValueData: "Omega Photobook Album"; Flags: uninsdeletekey; Tasks: assoc
Root: HKCU; Subkey: "Software\Classes\OmegaPhotobookStudio.Album\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\OmegaPhotobookStudio.exe,0"; Tasks: assoc
Root: HKCU; Subkey: "Software\Classes\OmegaPhotobookStudio.Album\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\OmegaPhotobookStudio.exe"" ""%1"""; Tasks: assoc
Root: HKCU; Subkey: "Software\Classes\OmegaPhotobookStudio.Template"; ValueType: string; ValueName: ""; ValueData: "Omega Photobook Template"; Flags: uninsdeletekey; Tasks: assoc
Root: HKCU; Subkey: "Software\Classes\OmegaPhotobookStudio.Template\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\OmegaPhotobookStudio.exe,0"; Tasks: assoc
Root: HKCU; Subkey: "Software\Classes\OmegaPhotobookStudio.Template\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\OmegaPhotobookStudio.exe"" ""%1"""; Tasks: assoc

[Run]
Filename: "{app}\OmegaPhotobookStudio.exe"; Description: "Launch Omega Photobook Studio"; Flags: nowait postinstall skipifsilent
