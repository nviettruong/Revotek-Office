; -- Installer Common --

#define ReadFileData(str Ext, str Key) \
  ReadIni(AddBackslash(SourcePath) + "associations.ini", Ext, Key)
#define protected i 0

#ifndef BRANDING_DIR
#define BRANDING_DIR '.'
#endif
#include BRANDING_DIR + '\defines.iss'

#ifndef PACKAGE_EDITION
#define PACKAGE_EDITION 'Community'
#endif
#ifndef VERSION
#define VERSION '0.0.0.0'
#endif
#define sAppVerShort Copy(VERSION,1,RPos('.',VERSION)-1)
#ifndef ARCH
#define ARCH 'x64'
#endif
#ifndef BUILD_DIR
#define BUILD_DIR '..\build\' + ARCH
#endif
#ifndef PACKAGE_CONFIG
#define PACKAGE_CONFIG 'package.config'
#endif
#ifndef VC_REDIST
#define VC_REDIST 'vc_redist.' + ARCH + '.exe'
#endif
#ifndef OUTPUT_DIR
#define OUTPUT_DIR '.'
#endif
#ifndef OUTPUT_FILE
#if PACKAGE_EDITION == 'Community'
#define OUTPUT_FILE sPackageName + '-' + VERSION + '-' + ARCH
#else
#define OUTPUT_FILE sPackageName + '-' + PACKAGE_EDITION + '-' + VERSION + '-' + ARCH
#endif
#endif

#if FileExists(BRANDING_DIR + '\branding.iss')
#include BRANDING_DIR + '\branding.iss'
#endif

#define sUpgradeCode                 "607FEE744E0B34C449B45E9F419BB297"

[Setup]
AppName                   ={#sAppName}
AppVerName                ={#sAppName} {#sAppVerShort}
AppVersion                ={#VERSION}
AppId                     ={#APP_REG_UNINST_KEY}
VersionInfoVersion        ={#VERSION}

AppPublisher              = {#sAppPublisher}
AppPublisherURL           = {#sAppPublisherURL}
AppSupportURL             = {#sAppSupportURL}
AppCopyright              = {#sAppCopyright}
AppComments               = {cm:defprogAppDescription}

DefaultGroupName          = {#sCompanyName}
;UsePreviousAppDir         =no
DirExistsWarning          =no
#if Int(DecodeVer(PREPROCVER,1)) >= 6
DefaultDirName            ={commonpf}\{#APP_PATH}
#else
DefaultDirName            ={pf}\{#APP_PATH}
#endif
DisableProgramGroupPage   = yes
DisableWelcomePage        = no
DEPCompatible             = no
ASLRCompatible            = no
DisableDirPage            = auto
AllowNoIcons              = yes
AlwaysShowDirOnReadyPage  = yes
UninstallDisplayIcon      = {app}\revotek.ico
#if PACKAGE_EDITION == "Community" | PACKAGE_EDITION == "XP"
UninstallDisplayName      = {#sAppName} {#sAppVerShort} ({#ARCH})
#else
UninstallDisplayName      = {#sAppName} ({#PACKAGE_EDITION}) {#sAppVerShort} ({#ARCH})
#endif
OutputDir                 ={#OUTPUT_DIR}
PrivilegesRequired        =admin
AppMutex                  ={code:getAppMutex}
ChangesAssociations       =yes
ChangesEnvironment        =yes
SetupMutex                =REVOTEK_OFFICE_SETUP
ShowLanguageDialog        =yes
UsePreviousLanguage       =no
; First entry of [Languages] (Vietnamese) is preselected.
LanguageDetectionMethod   =none

#if Ver < EncodeVer(6,0,0) & ARCH == "x64"
ArchitecturesAllowed              = x64
ArchitecturesInstallIn64BitMode   = x64
#elif Ver >= EncodeVer(6,0,0) & ARCH == "x64"
ArchitecturesAllowed              = x64compatible
ArchitecturesInstallIn64BitMode   = x64compatible
#elif ARCH == "arm64"
ArchitecturesAllowed              = arm64
ArchitecturesInstallIn64BitMode   = arm64
#endif

#ifdef _WIN_XP
MinVersion                        = 5.0
OnlyBelowVersion                  = 6.1
#endif
OutputBaseFileName                ={#OUTPUT_FILE}

#ifdef SIGN
SignTool                  =byparam $p
#endif

SetupIconFile={#BRANDING_DIR}\..\..\win-linux\extras\projicons\res\icons\desktopeditors.ico
WizardStyle=classic dynamic
WizardSizePercent=110,125
WizardImageFile={#BRANDING_DIR}\res\WizImage-Light-*.png
WizardImageFileDynamicDark={#BRANDING_DIR}\res\WizImage-Dark-*.png
WizardSmallImageFile={#BRANDING_DIR}\res\WizSmallImage-Light-*.png
WizardSmallImageFileDynamicDark={#BRANDING_DIR}\res\WizSmallImage-Dark-*.png
#if PACKAGE_EDITION == "Enterprise"
LicenseFile={#BRANDING_DIR}\..\common\license\commercial\LICENSE.rtf
#else
LicenseFile={#BRANDING_DIR}\..\common\license\opensource\LICENSE.rtf
#endif

#ifdef FAST_BUILD
SolidCompression=no
Compression=zip/1
#else
SolidCompression=yes
Compression=lzma2/ultra64
#endif
LZMAUseSeparateProcess=yes

[Languages]
; Revotek Office: six languages, shown in this order.
#ifndef LANG_DIR
#define LANG_DIR 'compiler:Languages'
#endif
Name: vi; MessagesFile: {#LANG_DIR}\Vietnamese.isl;
Name: en; MessagesFile: compiler:Default.isl;
Name: zh_CN; MessagesFile: {#LANG_DIR}\ChineseSimplified.isl;
Name: zh_TW; MessagesFile: ChineseTraditional_revotek.isl;
Name: ko; MessagesFile: compiler:Languages\Korean.isl;
Name: ja; MessagesFile: compiler:Languages\Japanese.isl;

[LangOptions]
; Setup sorts the list by name; leading hair spaces (U+200A) keep the order above.
vi.LanguageName=     Tiếng Việt
en.LanguageName=    English
zh_CN.LanguageName=   简体中文
zh_TW.LanguageName=  繁體中文
ko.LanguageName= 한국어
ja.LanguageName=日本語

[Messages]
; License page: neutral title and a short summary; the full AGPL text stays unchanged.
vi.WizardLicense=Giấy phép mã nguồn mở
vi.LicenseLabel=Phần mềm này được cung cấp theo giấy phép AGPL v3.
vi.LicenseLabel3=Revotek Office được phát triển từ phần mềm mã nguồn mở ONLYOFFICE. Tóm tắt giấy phép:%n• Bạn được dùng, sao chép, chia sẻ và sửa đổi phần mềm, kể cả cho kinh doanh.%n• Nếu phát hành lại, bạn phải giữ giấy phép này và cung cấp mã nguồn.%n• Phần mềm được cung cấp nguyên trạng, không kèm bảo hành.%nTóm tắt chỉ để tham khảo. Bản tiếng Anh dưới đây mới có hiệu lực.
en.WizardLicense=Open Source License
en.LicenseLabel=This software is provided under the GNU AGPL v3.
en.LicenseLabel3=Revotek Office is based on the open source software ONLYOFFICE. License summary:%n• You may use, copy, share and modify the software, including for business.%n• If you redistribute it, you must keep this license and provide the source code.%n• The software is provided as is, without warranty.%nThis summary is for reference only. The full text below is what applies.
zh_CN.WizardLicense=开源许可证
zh_TW.WizardLicense=開放原始碼授權條款
zh_CN.LicenseLabel=本软件依据 GNU AGPL v3 许可证提供。
zh_TW.LicenseLabel=本軟體依據 GNU AGPL v3 授權條款提供。
zh_CN.LicenseLabel3=Revotek Office 基于开源软件 ONLYOFFICE 开发。许可证摘要：%n• 您可以使用、复制、分享和修改本软件，包括用于商业用途。%n• 如果重新分发，您必须保留本许可证并提供源代码。%n• 本软件按“原样”提供，不附带任何担保。%n摘要仅供参考，以下方英文原文为准。
zh_TW.LicenseLabel3=Revotek Office 基於開放原始碼軟體 ONLYOFFICE 開發。授權條款摘要：%n• 您可以使用、複製、分享和修改本軟體，包括用於商業用途。%n• 如果重新分發，您必須保留本授權條款並提供原始碼。%n• 本軟體按「原樣」提供，不附帶任何擔保。%n摘要僅供參考，以下方英文原文為準。
ko.WizardLicense=오픈 소스 라이선스
ko.LicenseLabel=이 소프트웨어는 GNU AGPL v3에 따라 제공됩니다.
ko.LicenseLabel3=Revotek Office는 오픈 소스 소프트웨어 ONLYOFFICE를 기반으로 합니다. 라이선스 요약:%n• 상업적 용도를 포함하여 소프트웨어를 사용, 복사, 공유 및 수정할 수 있습니다.%n• 재배포하는 경우 이 라이선스를 유지하고 소스 코드를 제공해야 합니다.%n• 소프트웨어는 보증 없이 있는 그대로 제공됩니다.%n요약은 참고용이며 아래 영어 원문이 적용됩니다.
ja.WizardLicense=オープンソースライセンス
ja.LicenseLabel=本ソフトウェアは GNU AGPL v3 に基づいて提供されます。
ja.LicenseLabel3=Revotek Office はオープンソースソフトウェア ONLYOFFICE を基に開発されています。ライセンスの概要：%n• 商用を含め、本ソフトウェアの使用、複製、共有、変更ができます。%n• 再配布する場合は、本ライセンスを保持し、ソースコードを提供する必要があります。%n• 本ソフトウェアは現状のまま、無保証で提供されます。%n概要は参考用です。以下の英語の原文が適用されます。

[CustomMessages]
#include '_messages_revotek.iss'

[Files]
Source: "{#VC_REDIST}"; DestDir: {app}; Flags: deleteafterinstall; \
  AfterInstall: installVCRedist(ExpandConstant('{app}\vc_redist.{#ARCH}.exe'), ExpandConstant('{cm:InstallAdditionalComponents}')); \
  Check: not CheckVCRedist;

Source: "{#BUILD_DIR}\desktop\*"; DestDir: {app}; Excludes: "\editors\web-apps\apps\common\main\resources\help,\editors\web-apps\apps\documenteditor\main\resources\help,\editors\web-apps\apps\pdfeditor\main\resources\help,\editors\web-apps\apps\presentationeditor\main\resources\help,\editors\web-apps\apps\spreadsheeteditor\main\resources\help,\editors\web-apps\apps\visioeditor\main\resources\help"; Flags: ignoreversion recursesubdirs;
#if defined(_WIN_XP) | defined(EMBED_HELP)
Source: "{#BUILD_DIR}\help\*"; DestDir: {app}; Flags: ignoreversion recursesubdirs;
#endif
Source: "{#BUILD_DIR}\desktop\*.exe"; DestDir: {app}; Flags: recursesubdirs signonce;
Source: "{#BUILD_DIR}\desktop\*.dll"; DestDir: {app}; Flags: recursesubdirs signonce;
Source: "{#PACKAGE_CONFIG}"; DestDir: {app}\converter;
#if PACKAGE_EDITION == "Enterprise"
Source: "{#BRANDING_DIR}\..\common\license\commercial\LICENSE.txt"; DestDir: {app}; DestName: "EULA.txt";
#else
Source: "{#BRANDING_DIR}\..\common\license\opensource\LICENSE.txt"; DestDir: {app};
#endif
Source: "{#BRANDING_DIR}\..\common\license\3dparty\3DPARTYLICENSE"; DestDir: {app}; DestName: "3DPARTYLICENSE.txt";

[InstallDelete]
Type: files; Name: "{app}\app.ico";
Type: filesandordirs; Name: {app}\editors\sdkjs-plugins
Type: files; Name: "{commondesktop}\{#sOldAppIconName}.lnk"; Tasks: desktopicon;
Type: files; Name: "{group}\{#sOldAppIconName}.lnk";

[Tasks]
Name: desktopicon; Description: {cm:CreateDesktopIcon,{#sAppName}}; GroupDescription: {cm:AdditionalIcons};
;Name: fileassoc; Description: {cm:AssociateCaption};   GroupDescription: {cm:AssociateDescription};

[Icons]
;Name: {commondesktop}\{#sAppName}; FileName: {app}\{#NAME_EXE_OUT}; WorkingDir: {app}; Tasks: desktopicon;
Name: {commondesktop}\{#sAppIconName}; FileName: {app}\{#iconsExe}; WorkingDir: {app}; Tasks: desktopicon; IconFilename: {app}\revotek.ico; AppUserModelID: {#APP_USER_MODEL_ID};
Name: {group}\{#sAppIconName};         Filename: {app}\{#iconsExe}; WorkingDir: {app}; IconFilename: {app}\revotek.ico; AppUserModelID: {#APP_USER_MODEL_ID};
Name: {group}\{cm:Uninstall}; IconFilename: {app}\{#iconsExe}; IconIndex: 25; Filename: {uninstallexe}; WorkingDir: {app};
Name: "{group}\{cm:jumpDOCX}"; IconFilename: "{app}\{#iconsExe}"; IconIndex: 14; Filename: "{app}\{#iconsExe}"; Parameters: "--new:word";
Name: "{group}\{cm:jumpXLSX}"; IconFilename: "{app}\{#iconsExe}"; IconIndex: 15; Filename: "{app}\{#iconsExe}"; Parameters: "--new:cell";
Name: "{group}\{cm:jumpPPTX}"; IconFilename: "{app}\{#iconsExe}"; IconIndex: 16; Filename: "{app}\{#iconsExe}"; Parameters: "--new:slide";
#ifdef _ONLYOFFICE
Name: "{group}\{cm:jumpDOCXF}"; IconFilename: "{app}\{#iconsExe}"; IconIndex: 17; Filename: "{app}\{#iconsExe}"; Parameters: "--new:form";
#endif

[Run]
;Filename: {app}\{#NAME_EXE_OUT}; Description: {cm:Launch,{#sAppName}}; Flags: postinstall nowait skipifsilent;
Filename: {app}\{#iconsExe}; Description: {cm:Launch,{#sAppName}}; Flags: postinstall nowait skipifsilent runasoriginaluser;
;Filename: http://www.onlyoffice.com/remove-portal-feedback-form.aspx; Description: Visit website; Flags: postinstall shellexec nowait
;Filename: ms-settings:defaultapps; Description: {cm:runOpenDefaultApps}; Flags:postinstall shellexec nowait unchecked; MinVersion: 10.0.10240;
#sub LoopRunAssoc
#define iExt FA_ARR[i]
#define iProgID ASCC_REG_PREFIX + "." + ReadFileData(iExt, "ProgID")
Filename: "{app}\{#iconsExe}"; Parameters: "--assoc .{#iExt}:{#iProgId}"; Flags: nowait runasoriginaluser; MinVersion: 10.0; Check: isAssociateExtension({#i})
#endsub
#for {i = 0; i < DimOf(FA_ARR); i++} LoopRunAssoc

[Registry]
;Root: HKLM; Subkey: {#APP_REG_PATH};  Flags: uninsdeletekey;
Root: HKLM; Subkey: {#APP_REG_PATH};  ValueType: string;   ValueName: AppPath;    ValueData: {app};               Flags: uninsdeletevalue;
Root: HKLM; Subkey: {#APP_REG_PATH};  ValueType: string;   ValueName: locale;     ValueData: {code:getAppPrevLang}; Flags: uninsdeletevalue;
Root: HKCU; Subkey: {#APP_REG_PATH};  ValueType: string;   ValueName: locale;     ValueData: {code:getAppPrevLang}; Flags: uninsdeletevalue;
Root: HKLM; Subkey: {#APP_REG_PATH};  ValueType: qword;    ValueName: timestamp;  ValueData: {code:getPosixTime}; Flags: uninsdeletevalue;
Root: HKLM; Subkey: "{#APP_REG_PATH}"; ValueType: "string"; ValueName: "PackageArch";    ValueData: "{#ARCH}";            Flags: uninsdeletevalue;
Root: HKLM; Subkey: "{#APP_REG_PATH}"; ValueType: "string"; ValueName: "PackageEdition"; ValueData: "{#PACKAGE_EDITION}"; Flags: uninsdeletevalue;
Root: HKLM; Subkey: "{#APP_REG_PATH}"; ValueType: "string"; ValueName: "PackageType";    ValueData: "inno";               Flags: uninsdeletevalue;

; Default Apps
Root: HKLM; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "{#ASCC_REG_REGISTERED_APP_NAME}"; ValueData: "{#APP_REG_PATH}\Capabilities"; Flags: uninsdeletevalue

Root: HKLM; Subkey: "{#APP_REG_PATH}\Capabilities"; Flags: uninsdeletekey
Root: HKLM; Subkey: "{#APP_REG_PATH}\Capabilities"; ValueType: string; ValueName: "ApplicationIcon"; ValueData: "{app}\{#iconsExe},0"
Root: HKLM; Subkey: "{#APP_REG_PATH}\Capabilities"; ValueType: string; ValueName: "ApplicationName"; ValueData: "{#sAppName}"
Root: HKLM; Subkey: "{#APP_REG_PATH}\Capabilities"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "{cm:defprogAppDescription}"

#sub LoopCapabilities
#define iExt FA_ARR[i]
#define iProgID ASCC_REG_PREFIX + "." + ReadFileData(iExt, "ProgID")
Root: HKLM; Subkey: "{#APP_REG_PATH}\Capabilities\FileAssociations"; ValueType: string; ValueName: ".{#iExt}"; ValueData: "{#iProgID}"
#endsub
#for {i = 0; i < DimOf(FA_ARR); i++} LoopCapabilities
Root: HKLM; Subkey: "{#APP_REG_PATH}\Capabilities\URLAssociations"; ValueType: string; ValueName: "{#sAppProtocol}"; ValueData: "{#ASSOC_PROG_ID}"

; Classes
Root: HKLM; Subkey: "Software\Classes\{#ASSOC_PROG_ID}"; ValueType: string; ValueData: "{#ASSOC_APP_FRIENDLY_NAME}"; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\{#ASSOC_PROG_ID}\DefaultIcon"; ValueType: string; ValueData: "{app}\{#iconsExe},0"
Root: HKLM; Subkey: "Software\Classes\{#ASSOC_PROG_ID}\shell\open"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "{#ASSOC_APP_FRIENDLY_NAME}"
Root: HKLM; Subkey: "Software\Classes\{#ASSOC_PROG_ID}\shell\open\command"; ValueType: string; ValueData: """{app}\{#iconsExe}"" ""%1"""

#sub LoopClassesProgIds
#define iExt FA_ARR[i]
#define iProgID ASCC_REG_PREFIX + "." + ReadFileData(iExt, "ProgID")
Root: HKLM; Subkey: "Software\Classes\{#iProgID}"; ValueType: string; ValueData: "{#ReadFileData(iExt,'TypeName')}"; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\{#iProgID}"; ValueType: string; ValueName: "FriendlyTypeName"; ValueData: "@{app}\{#iconsExe},-{#ReadFileData(iExt,'FriendlyTypeNameResource')}"; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\{#iProgID}"; ValueType: string; ValueName: "AppUserModelID"; ValueData: "{#APP_USER_MODEL_ID}"
Root: HKLM; Subkey: "Software\Classes\{#iProgID}\Application"; ValueType: string; ValueName: "ApplicationName"; ValueData: "{#sAppName}"
Root: HKLM; Subkey: "Software\Classes\{#iProgID}\Application"; ValueType: string; ValueName: "ApplicationIcon"; ValueData: "{app}\{#iconsExe},33"; MinVersion: 10.0; OnlyBelowVersion: 10.0.22000
#if ReadFileData(iExt,'IconResource') != ""
Root: HKLM; Subkey: "Software\Classes\{#iProgID}\DefaultIcon"; ValueType: string; ValueData: "{app}\{#iconsExe},{#ReadFileData(iExt,'IconResource')}"
#endif
Root: HKLM; Subkey: "Software\Classes\{#iProgID}\shell\open\command"; ValueType: string; ValueData: """{app}\{#iconsExe}"" ""%1"""
#endsub
#for {i = 0; i < DimOf(FA_ARR); i++} LoopClassesProgIds

Root: HKLM; Subkey: "Software\Classes\{#sAppProtocol}"; ValueType: string; ValueData: "URL:{#sAppName} Protocol"; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\{#sAppProtocol}"; ValueType: string; ValueName: "URL Protocol"
Root: HKLM; Subkey: "Software\Classes\{#sAppProtocol}\DefaultIcon"; ValueType: string; ValueData: "{app}\{#iconsExe},0"
Root: HKLM; Subkey: "Software\Classes\{#sAppProtocol}\shell\open\command"; ValueType: string; ValueData: """{app}\{#iconsExe}"" ""%1"""

#sub LoopClassesExt
#define iExt FA_ARR[i]
#define iProgID ASCC_REG_PREFIX + "." + ReadFileData(iExt, "ProgID")
Root: HKCU; Subkey: "Software\Classes\.{#iExt}"; ValueType: string; ValueData: "{#iProgID}"; Flags: dontcreatekey uninsdeletekeyifempty uninsdeletevalue; Check: isAssociateExtension({#i})
Root: HKLM; Subkey: "Software\Classes\.{#iExt}"; ValueType: string; ValueData: "{#iProgID}"; Flags: uninsdeletekeyifempty uninsdeletevalue; Check: isAssociateExtension({#i})
Root: HKLM; Subkey: "Software\Classes\.{#iExt}\OpenWithProgIds"; ValueType: string; ValueName: "{#iProgID}"; Flags: uninsdeletekeyifempty uninsdeletevalue
#endsub
#for {i = 0; i < DimOf(FA_ARR); i++} LoopClassesExt

#sub LoopShellNew
#define iExt SN_ARR[i]
#define iProgID ASCC_REG_PREFIX + "." + ReadFileData(iExt, "ProgID")
Root: HKLM; Subkey: "Software\Classes\.{#iExt}\{#iProgID}"; Flags: uninsdeletekey
Root: HKLM; Subkey: "Software\Classes\.{#iExt}\{#iProgID}\ShellNew"; ValueType: string; ValueName: "FileName"; ValueData: "{app}\converter\empty\{cm:EmptyLangDir}\new.{#iExt}"
Root: HKLM; Subkey: "Software\Classes\.{#iExt}\{#iProgID}\ShellNew"; ValueType: string; ValueName: "MenuText"; ValueData: "@{app}\{#iconsExe},-{#ReadFileData(iExt,'MenuText')}"
Root: HKLM; Subkey: "Software\Classes\.{#iExt}\{#iProgID}\ShellNew"; ValueType: string; ValueName: "ItemName"; ValueData: "@{app}\{#iconsExe},-{#ReadFileData(iExt,'ItemName')}"
#endsub
#for {i = 0; i < DimOf(SN_ARR); i++} LoopShellNew

[UninstallDelete]
Type: filesandordirs; Name: "{app}\..\{#UPD_PATH}";
Type: files; Name: "{app}\svcrestart.bat";

[Code]
#include '_code.iss'

#ifdef PREPROCSAVE
#expr SaveToFile(AddBackslash(SourcePath) + "desktop_preprocessed.iss")
#endif
