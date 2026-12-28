; -- Revotek Office Defines --
; Modified by Công ty TNHH Giải pháp và Dịch vụ Revotek on 2026-12-27; based on the original ONLYOFFICE software developed by Ascensio System SIA.

#define sCompanyName                    "Revotek"
; Own key: the uninstaller deletes Software\<sIntCompanyName> completely.
#define sIntCompanyName                 "RevotekOffice"
#define sProductName                    "Office"
#define sIntProductName                 "DesktopEditors"
#define sAppName                        str(sCompanyName + " " + sProductName)
#define sPackageName                    str(sIntCompanyName + "-" + sIntProductName)
#define sAppPublisher                   "Công ty TNHH Giải pháp và Dịch vụ Revotek"
#define sAppPublisherURL                ""
#define sAppSupportURL                  ""
#define sAppCopyright                   str("© Ascensio System SIA " + GetDateTimeString("yyyy",,) + ". Modifications © " + sAppPublisher + ".")
#define sAppIconName                    "Revotek Office"
#define sOldAppIconName                 "Revotek Office (old)"
#define sAppProtocol                    'revotek-office'

#define APP_PATH                        str(sIntCompanyName + "\" + sIntProductName)
#define UPD_PATH                        str(sIntProductName + "Updates")
#define APP_REG_PATH                    str("Software\" + APP_PATH)
#define APP_REG_UNINST_KEY              str(sCompanyName + " " + sProductName)
#define APP_USER_MODEL_ID               "Revotek.Office.1"
#define APP_MUTEX_NAME                  "REVOTEK_OFFICE"
#define APPWND_CLASS_NAME               "RevotekOfficeWindowClass"
#define NO_UPDATES

#define iconsExe                        "DesktopEditors.exe"
#define NAME_EXE_OUT                    "editors.exe"

#define ASSC_APP_NAME                   "Revotek Office"
#define ASCC_REG_PREFIX                 "RevotekOffice"
#define ASCC_REG_REGISTERED_APP_NAME    "Revotek Office"
#define ASSOC_PROG_ID                   "RevotekOffice.Editors"
#define ASSOC_APP_FRIENDLY_NAME         "Revotek Office"

#dim FA_ARR[61] { \
  "csv", \
  "djvu", \
  "doc", \
  "docm", \
  "docx", \
  "dot", \
  "dotm", \
  "dotx", \
  "dps", \
  "dpt", \
  "epub", \
  "fb2", \
  "fodp", \
  "fods", \
  "fodt", \
  "hwp", \
  "hwpx", \
  "key", \
  "md", \
  "numbers", \
  "odg", \
  "odp", \
  "ods", \
  "odt", \
  "otp", \
  "ots", \
  "ott", \
  "oxps", \
  "pages", \
  "pdf", \
  "pot", \
  "potm", \
  "potx", \
  "pps", \
  "ppsm", \
  "ppsx", \
  "ppt", \
  "pptm", \
  "pptx", \
  "rtf", \
  "stw", \
  "sxc", \
  "sxi", \
  "sxw", \
  "tsv", \
  "vsdm", \
  "vsdx", \
  "vssm", \
  "vssx", \
  "vstm", \
  "vstx", \
  "wps", \
  "wpt", \
  "xls", \
  "xlsb", \
  "xlsm", \
  "xlsx", \
  "xlt", \
  "xltm", \
  "xltx", \
  "xps" \
}

#dim SN_ARR[4] { \
  "docx", \
  "xlsx", \
  "pptx", \
  "pdf" \
}
