; Installer di Promise (VST3) - compilato da GitHub Actions con Inno Setup
#ifndef PluginDir
  #define PluginDir "..\build\Promise_artefacts\Release\VST3\Promise.vst3"
#endif
#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif

[Setup]
AppId={{7C1E5A52-3B8D-4E0A-9F2D-61A8C0B4D9E3}
AppName=Promise
AppVersion={#AppVersion}
AppPublisher=ymMatyy
DefaultDirName={commoncf64}\VST3\Promise.vst3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=yes
OutputBaseFilename=Promise-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
UninstallDisplayName=Promise (VST3)
CloseApplications=no

[Languages]
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"

[InstallDelete]
; toglie la versione precedente prima di copiare quella nuova
Type: filesandordirs; Name: "{app}"

[Files]
Source: "{#PluginDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Code]
procedure CurPageChanged(CurPageID: Integer);
begin
  if CurPageID = wpFinished then
    WizardForm.FinishedLabel.Caption :=
      'Promise e'' stato installato in C:\Program Files\Common Files\VST3.' + #13#10 + #13#10 +
      'In FL Studio apri Options > Manage plugins e premi "Find installed plugins". ' +
      'Se FL Studio era aperto, riavvialo.';
end;
