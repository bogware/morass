; Inno Setup script for VocalForge (Windows).
; Invoked by build_installer.ps1 with:
;   /DAppVersion=<x.y.z>  /DSourceRoot=<artefacts dir>  /DOutputDir=<dist dir>

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceRoot
  #define SourceRoot "..\..\build\VocalForge_artefacts\Release"
#endif
#ifndef OutputDir
  #define OutputDir "..\..\dist"
#endif

#define AppName     "VocalForge"
#define Publisher   "Morass Audio"

[Setup]
AppId={{B8B6F2B0-1C2D-4E5A-9F00-VOCALFORGE001}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#Publisher}
DefaultDirName={autopf}\{#Publisher}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
OutputDir={#OutputDir}
OutputBaseFilename={#AppName}-{#AppVersion}-windows-setup
Compression=lzma2
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern

[Components]
Name: "vst3";       Description: "VST3 plugin"; Types: full custom; Flags: checkablealone
Name: "standalone"; Description: "Standalone application"; Types: full custom

[Files]
; VST3 (folder bundle) -> common VST3 directory
Source: "{#SourceRoot}\VST3\{#AppName}.vst3\*"; \
    DestDir: "{commoncf64}\VST3\{#AppName}.vst3"; \
    Flags: recursesubdirs createallsubdirs ignoreversion; Components: vst3

; Standalone app -> Program Files
Source: "{#SourceRoot}\Standalone\{#AppName}.exe"; \
    DestDir: "{app}"; Flags: ignoreversion; Components: standalone

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppName}.exe"; Components: standalone
