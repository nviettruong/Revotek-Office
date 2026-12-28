"""python js.py: build phần web (web-apps, sdkjs, trang mở đầu)."""
import env, os, sys, time
B = r"C:\oo\build_tools"; os.chdir(B)
sys.path[:0] = [B + "/scripts"]
import config, base
config.parse(); base.set_env("BUILD_PLATFORM", config.option("platform")); config.parse_defaults()
base.check_build_version(B); base.configure_common_apps()
import build_js
t = time.time(); build_js.make(); print(f"##### js OK ({time.time()-t:.0f}s)")
