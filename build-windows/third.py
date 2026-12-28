"""python third.py v8 | rest | <tên module...>: build thư viện bên thứ ba."""
import env, importlib, os, sys, time
B = r"C:\oo\build_tools"
os.chdir(B)
for d in ("", "/scripts", "/scripts/develop", "/scripts/develop/vendor", "/scripts/core_common", "/scripts/core_common/modules", "/scripts/core_common/modules/android"):
    sys.path.append(B + d)
import config, base
config.parse(); base.set_env("BUILD_PLATFORM", config.option("platform")); config.parse_defaults()
base.check_build_version(B); base.configure_common_apps()
rest = "boost libxml2 cef icu openssl html2 iwork md hunspell harfbuzz glew hyphen googletest oo_brotli heif websocket_all".split()
names = rest if sys.argv[1] == "rest" else sys.argv[1:]
bad = []
for n in names:
    t = time.time(); os.chdir(B + r"\scripts\core_common")
    try:
        m = importlib.import_module(n)
        m.make(False) if n in ("iwork", "hunspell") else m.make()
        s = "OK"
    except (Exception, SystemExit) as e:
        s = f"LOI {type(e).__name__}: {e}"; bad.append(n)
    print(f"##### {n}: {s} ({time.time()-t:.0f}s)", flush=True)
sys.exit(1 if bad else 0)
