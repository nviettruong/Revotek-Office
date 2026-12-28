"""python sdk.py: ghép lại sdkjs bản desktop rồi chép 2 tệp chính của từng loại vào bản chạy được."""
import env, os, sys, shutil
B = r"C:\oo\build_tools"; sys.path[:0] = [B + "/scripts"]
import base, build_js, config
os.chdir(B); config.parse(); base.set_env("BUILD_PLATFORM", "win_64"); config.parse_defaults()
base.check_build_version(B); base.set_env("NODE_ENV", "production")
build_js.build_sdk_desktop(r"C:\oo\sdkjs\build")
build_js.correct_sdkjs_licence(r"C:\oo\sdkjs\deploy\sdkjs")
O = B + r"\out\win_64\onlyoffice\DesktopEditors\editors\sdkjs"
for k in ("word", "cell", "slide", "visio"):
    for f in ("sdk-all-min.js", "sdk-all.js"):
        a, b = rf"C:\oo\sdkjs\deploy\sdkjs\{k}\{f}", rf"{O}\{k}\{f}"
        shutil.copy(a, b)
        print(k, f, os.path.getsize(b), "->", os.path.getsize(a), b"RevotekExportPdf" in open(a, "rb").read())
print("##### sdk OK")
