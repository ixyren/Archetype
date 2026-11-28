[Setup]
AppName=Archetype
AppVersion=2.1
AppVerName=Archetype v2.1
AppPublisher=Javier Medina (iXyren)
AppPublisherURL=https://github.com/ixyren
DefaultDirName={autopf}\Archetype
DefaultGroupName=Archetype
AllowNoIcons=yes
InfoBeforeFile=info.txt
OutputDir=build
OutputBaseFilename=Archetype_v2.1_Installer
SetupIconFile=src-cpp\icon.ico
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\Archetype.exe
UninstallDisplayName=Archetype
ArchitecturesInstallIn64BitMode=x64os
Uninstallable=not WizardIsTaskSelected('portable')
PrivilegesRequired=lowest

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Tasks]
Name: "normal"; Description: "Instalación Normal (Recomendado, permite desinstalación desde Windows)"; GroupDescription: "Modo de Instalación:"; Flags: exclusive
Name: "portable"; Description: "Modo Portable (Ideal para memorias USB, sin registros)"; GroupDescription: "Modo de Instalación:"; Flags: exclusive unchecked
Name: "desktopicon"; Description: "Crear acceso directo en el escritorio"; GroupDescription: "Opciones adicionales:"; Check: not WizardIsTaskSelected('portable')

[Files]
Source: "Archetype.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "GoogleSans-VariableFont_GRAD,opsz,wght.ttf"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Archetype"; Filename: "{app}\Archetype.exe"; Check: not WizardIsTaskSelected('portable')
Name: "{group}\Desinstalar Archetype"; Filename: "{uninstallexe}"; Check: not WizardIsTaskSelected('portable')
Name: "{autodesktop}\Archetype"; Filename: "{app}\Archetype.exe"; Tasks: desktopicon; Check: not WizardIsTaskSelected('portable')

