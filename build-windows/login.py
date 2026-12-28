"""python login.py: build lại trang mở đầu rồi chép vào bản web."""
import env, os, sys, shutil
B = r"C:\oo\build_tools"; sys.path[:0] = [B + "/scripts"]
import base
base.check_build_version(B); base.set_env("NODE_ENV", "production")
L = r"C:\oo\desktop-apps\common\loginpage"
base.cmd_in_dir(L + r"\build", "python", ["build_all.py"])
for f in ("index.html", "noconnect.html", "addon.html"): shutil.copy(rf"{L}\deploy\{f}", rf"{B}\out\js\onlyoffice\desktop\{f}")
print("##### login OK")
