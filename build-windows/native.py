"""python native.py list | <từ> <đến>: build các dự án C++ theo thứ tự trong sln.json (đánh số từ 0)."""
import env, os, sys, time
B = r"C:\oo\build_tools"; os.chdir(B)
sys.path[:0] = [B + "/scripts"]
import config, base
config.parse(); base.set_env("BUILD_PLATFORM", "win_64"); config.parse_defaults()
base.check_build_version(B); base.configure_common_apps()
# giống make.py của ONLYOFFICE
config.extend_option("qmake_addon", "URL_WEBAPPS_HELP=https://download.onlyoffice.com/install/desktop/editors/help/v" + base.get_env("PRODUCT_VERSION") + "/apps")
config.extend_option("config", "updmodule")
base.set_env_default("DESKTOP_URL_UPDATES_MAIN_CHANNEL", "https://download.onlyoffice.com/install/desktop/editors/windows/onlyoffice/appcast.json")
base.set_env_default("DESKTOP_URL_UPDATES_DEV_CHANNEL", "https://download.onlyoffice.com/install/desktop/editors/windows/onlyoffice/appcastdev.json")
import sln, qmake
P = sln.get_projects("./sln.json", "win_64")
if sys.argv[1] == "list":
    for i, p in enumerate(P): print(i, p)
    print(config.options); sys.exit()
for i in range(int(sys.argv[1]), min(int(sys.argv[2]) + 1, len(P))):
    t = time.time(); print(f"===== {i} {P[i]}", flush=True)
    try: qmake.make("win_64", P[i])
    except SystemExit as e: print(f"##### {i} LOI {P[i]}: {e}", flush=True); sys.exit(1)
    print(f"##### {i} OK {os.path.basename(P[i])} ({time.time()-t:.0f}s)", flush=True)
