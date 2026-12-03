; Inno Setup script -> menghasilkan installer\Output\RentalMotorKito_Setup.exe
; Download Inno Setup (gratis): https://jrsoftware.org/isdl.php
; Jalankan deploy.bat dulu, lalu buka file ini di Inno Setup dan klik Compile (Ctrl+F9).

#define MyAppName "Kito Rental Motor"
#define MyAppVersion "1.1.0"
#define MyAppExe "RentalMotor.exe"

[Setup]
AppId={{B7C1D1E0-5A3F-4C57-9C0A-4B1E6F2A9D11}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher=Kito Rental Motor
DefaultDirName={autopf}\KitoRentalMotor
DefaultGroupName={#MyAppName}
OutputDir=Output
OutputBaseFilename=RentalMotorKito_Setup
SetupIconFile=..\resources\logo.ico
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallDisplayIcon={app}\{#MyAppExe}

[Tasks]
Name: "desktopicon"; Description: "Buat shortcut di Desktop"; GroupDescription: "Shortcut:"

[Files]
Source: "..\dist\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion
; koneksi.ini ditulis aplikasi di folder program, jadi beri izin tulis
[Dirs]
Name: "{app}"; Permissions: users-modify

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExe}"
Name: "{group}\Hapus {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExe}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExe}"; Description: "Jalankan {#MyAppName}"; Flags: nowait postinstall skipifsilent
