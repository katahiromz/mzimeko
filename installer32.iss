#define MyAppName "MZ-IME Korean Input"
#define MyAppVersion "1.0.0"

[Setup]
AppId={{C4ACDE89-D3DD-4A3F-95EF-8D13F5E1573F}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
DefaultDirName={pf}\mzimeko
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
Source: "LICENSE.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "build32\Release\ime_setup32.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "build32\Release\mzimeko.ime"; DestDir: "{app}\x86"; Flags: ignoreversion

[Icons]
Name: "{group}\README.md"; Filename: "{app}\README.md"
Name: "{group}\LICENSE.txt"; Filename: "{app}\LICENSE.txt"

[Run]
Filename: "{app}\ime_setup32.exe"; Flags: waituntilterminated
