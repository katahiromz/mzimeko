#define MyAppName "MZ-IME Korean Input"
#define MyAppVersion "1.0.0"

[Setup]
AppId={{F45148F8-88B5-4A15-9B9D-52FB0D4C0D20}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
DefaultDirName={pf}\mzimeko
DefaultGroupName={#MyAppName}
OutputDir=.
OutputBaseFilename=mzimeko-{#MyAppVersion}-setup
Compression=lzma
SolidCompression=yes
ArchitecturesAllowed=x86 x64
ArchitecturesInstallIn64BitMode=x64
DisableDirPage=yes
PrivilegesRequired=admin

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "LICENSE.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "build32\Release\ime_setup32.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "build64\Release\ime_setup64.exe"; DestDir: "{app}"; Flags: ignoreversion; Check: IsWin64
Source: "build32\Release\mzimeko.ime"; DestDir: "{app}\x86"; Flags: ignoreversion
Source: "build64\Release\mzimeko.ime"; DestDir: "{app}\x64"; Flags: ignoreversion; Check: IsWin64

[Icons]
Name: "{group}\README.md"; Filename: "{app}\README.md"
Name: "{group}\LICENSE.txt"; Filename: "{app}\LICENSE.txt"

[Run]
Filename: "{app}\ime_setup32.exe"; Flags: waituntilterminated; Check: not IsWin64
Filename: "{app}\ime_setup64.exe"; Flags: waituntilterminated; Check: IsWin64
