#define MyAppName "MZ-IMEKO"
#define MyAppVersion "1.0.0"

[Setup]
AppId={{F45148F8-88B5-4A15-9B9D-52FB0D4C0D10}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
DefaultDirName={autopf}\MZ-IMEKO
DefaultGroupName={#MyAppName}
OutputDir=.
OutputBaseFilename=mzimeko-{#MyAppVersion}-x86-setup
Compression=lzma
SolidCompression=yes
ArchitecturesAllowed=x86
DisableDirPage=yes
PrivilegesRequired=admin

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "build32\src\Release\ime_setup32.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "build32\src\Release\mzimeko.ime"; DestDir: "{app}\x86"; Flags: ignoreversion

[Icons]
Name: "{group}\README.md"; Filename: "{app}\README.md"

[Run]
Filename: "{app}\ime_setup32.exe"; Flags: waituntilterminated
