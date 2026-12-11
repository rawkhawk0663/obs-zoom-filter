; Windows-Installer fuer obs-zoom-filter (Inno Setup 6)
; Wird in GitHub Actions gebaut, siehe .github/workflows/build-project.yaml

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\release\Release\obs-zoom-filter"
#endif
#ifndef OutputDir
  #define OutputDir "..\release"
#endif
#ifndef OutputName
  #define OutputName "obs-zoom-filter-windows-x64-Installer"
#endif

[Setup]
AppId={{7C3E2A91-5B4D-4F0E-9A63-2D8E1F4B7C15}
AppName=OBS Content Zoom (mask-safe)
AppVersion={#AppVersion}
AppVerName=OBS Content Zoom (mask-safe) {#AppVersion}
AppPublisher=rawkhawk0663
AppPublisherURL=https://github.com/rawkhawk0663/obs-zoom-filter
AppSupportURL=https://github.com/rawkhawk0663/obs-zoom-filter/issues
AppUpdatesURL=https://github.com/rawkhawk0663/obs-zoom-filter/releases
DefaultDirName={commonappdata}\obs-studio\plugins\obs-zoom-filter
DisableDirPage=yes
DisableProgramGroupPage=yes
UninstallFilesDir={app}\uninstall
UninstallDisplayName=OBS Content Zoom (mask-safe)
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OutputDir}
OutputBaseFilename={#OutputName}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "german"; MessagesFile: "compiler:Languages\German.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[CustomMessages]
german.ObsRunning=OBS Studio läuft gerade.%n%nBitte schliesse OBS und klicke dann auf "Wiederholen".
english.ObsRunning=OBS Studio is currently running.%n%nPlease close OBS and click "Retry".

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Excludes: "*.pdb"; Flags: ignoreversion recursesubdirs createallsubdirs

[Code]
function IsObsRunning(): Boolean;
var
  Locator, Service, Processes: Variant;
begin
  Result := False;
  try
    Locator := CreateOleObject('WbemScripting.SWbemLocator');
    Service := Locator.ConnectServer('.', 'root\CIMV2');
    Processes := Service.ExecQuery('SELECT Name FROM Win32_Process WHERE Name = ''obs64.exe''');
    Result := Processes.Count > 0;
  except
    Result := False;
  end;
end;

function InitializeSetup(): Boolean;
begin
  Result := True;
  while IsObsRunning() do
  begin
    if MsgBox(CustomMessage('ObsRunning'), mbError, MB_RETRYCANCEL) = IDCANCEL then
    begin
      Result := False;
      Exit;
    end;
  end;
end;
