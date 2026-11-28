[Setup]
AppName=Archetype
AppVersion=2.2
AppVerName=Archetype v2.2
AppPublisher=iXyren (Javier Medina)
AppPublisherURL=https://github.com/ixyren
AppSupportURL=https://github.com/ixyren/Archetype
DefaultDirName={autopf}\Archetype
DefaultGroupName=Archetype
AllowNoIcons=yes
InfoBeforeFile=info.txt
OutputDir=build
OutputBaseFilename=Archetype_v2.2_Installer
SetupIconFile=src-cpp\icon.ico
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern dark windows11 hidebevels
WizardBackColor=#111215
WizardBackColorDynamicDark=#111215
WizardImageFile=installer_assets\wizard_banner.png
WizardImageFileDynamicDark=installer_assets\wizard_banner.png
WizardSmallImageFile=installer_assets\wizard_small.png
WizardSmallImageFileDynamicDark=installer_assets\wizard_small.png
WizardImageStretch=yes
DisableWelcomePage=no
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

[Run]
Filename: "{app}\Archetype.exe"; Description: "Ejecutar Archetype ahora"; Flags: nowait postinstall skipifsilent
