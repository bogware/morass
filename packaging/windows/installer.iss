; Inno Setup script for Morass (Windows).
; Invoked by build_installer.ps1 with:
;   /DAppVersion=<x.y.z>  /DSourceRoot=<artefacts dir>  /DOutputDir=<dist dir>

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceRoot
  #define SourceRoot "..\..\build\Morass_artefacts\Release"
#endif
#ifndef OutputDir
  #define OutputDir "..\..\dist"
#endif

#define AppName     "Morass"
#define Publisher   "Morass Audio"

[Setup]
; Frozen install identity (uninstall key). Generated once for the public release
; — never change it, or upgrades will orphan the previous install.
AppId={{7C3E9A52-1B8D-4F6A-9E2C-5A4D8B1F0C73}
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
