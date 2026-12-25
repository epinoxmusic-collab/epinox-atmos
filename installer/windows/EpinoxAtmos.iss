; EPINOX ATMOS - instalador Windows (Inno Setup 6)
; Uso (o CI faz isso): ISCC /DAppVersion=1.1.0 /DVst3Dir=<pasta com "EPINOX ATMOS.vst3"> /DClapDir=<pasta com "EPINOX ATMOS.clap"> EpinoxAtmos.iss

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef Vst3Dir
  #define Vst3Dir "..\..\build\EpinoxAtmos_artefacts\Release\VST3"
#endif
#ifndef ClapDir
  #define ClapDir "..\..\build\EpinoxAtmos_artefacts\Release\CLAP"
#endif

[Setup]
AppId={{1922695A-23D7-4B4F-A0B9-7E14D6933686}
AppName=EPINOX ATMOS
AppVersion={#AppVersion}
AppVerName=EPINOX ATMOS {#AppVersion}
AppPublisher=EPINOX MUSIC
AppPublisherURL=https://epinoxmusic.com
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
Uninstallable=yes
UninstallDisplayName=EPINOX ATMOS (VST3 + CLAP)
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; Windows 10 (1607) ou mais novo: minimo do JUCE usado no build
MinVersion=10.0.14393
PrivilegesRequired=admin
OutputDir=..\..\installer-out
OutputBaseFilename=EPINOX-ATMOS-v{#AppVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
; tela com a marca EPINOX (gerada por tools/make_installer_art.py a partir do logo original)
WizardImageFile=..\branding\wizard-100.bmp,..\branding\wizard-125.bmp,..\branding\wizard-150.bmp,..\branding\wizard-175.bmp,..\branding\wizard-200.bmp,..\branding\wizard-250.bmp
WizardSmallImageFile=..\branding\wizard-small-100.bmp,..\branding\wizard-small-125.bmp,..\branding\wizard-small-150.bmp,..\branding\wizard-small-175.bmp,..\branding\wizard-small-200.bmp,..\branding\wizard-small-250.bmp
WizardImageStretch=no
WizardImageBackColor=$080505

[Languages]
Name: "pt"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Types]
Name: "full"; Description: "VST3 + CLAP (recomendado)"
Name: "custom"; Description: "Escolher"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 (Ableton Live, FL Studio, Cubase, Studio One...)"; Types: full custom
Name: "clap"; Description: "CLAP (Bitwig, Reaper, FL Studio 2024+...)"; Types: full

[InstallDelete]
; remove copia antiga antes de instalar (evita sobra de arquivos de versoes anteriores)
Type: filesandordirs; Name: "{commoncf64}\VST3\EPINOX ATMOS.vst3"
Type: files; Name: "{commoncf64}\CLAP\EPINOX ATMOS.clap"

[Files]
Source: "{#Vst3Dir}\EPINOX ATMOS.vst3\*"; DestDir: "{commoncf64}\VST3\EPINOX ATMOS.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ClapDir}\EPINOX ATMOS.clap"; DestDir: "{commoncf64}\CLAP"; Components: clap; Flags: ignoreversion

[Messages]
pt.WelcomeLabel1=EPINOX ATMOS {#AppVersion}
pt.WelcomeLabel2=Atmospheric Sound Engine da EPINOX MUSIC.%n%nFeel the Invisible: atmosferas, drones e texturas para os seus sets e producoes.%n%nVai instalar o EPINOX ATMOS em VST3 e CLAP. Feche a DAW antes de continuar.
en.WelcomeLabel1=EPINOX ATMOS {#AppVersion}
en.WelcomeLabel2=Atmospheric Sound Engine by EPINOX MUSIC.%n%nFeel the Invisible.%n%nThis will install EPINOX ATMOS (VST3 and CLAP). Close your DAW before continuing.
pt.FinishedLabel=Instalacao concluida. Abra o Ableton Live, va em Preferencias > Plug-ins e clique em Rescan. O EPINOX ATMOS aparece em Plug-ins > VST3 > EPINOX MUSIC (instrumento). Bitwig/Reaper: formato CLAP.
en.FinishedLabel=Done. Open Ableton Live, go to Settings > Plug-ins and click Rescan.
