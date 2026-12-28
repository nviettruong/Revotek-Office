"""python deploy.py: gom bản chạy được vào build_tools/out/win_64."""
import env, os, sys, time
B = r"C:\oo\build_tools"; os.chdir(B)
sys.path[:0] = [B + "/scripts"]
import config, base
config.parse(); base.set_env("BUILD_PLATFORM", "win_64"); config.parse_defaults()
base.check_build_version(B); base.configure_common_apps()
import deploy_desktop
t = time.time(); deploy_desktop.make(); print(f"##### deploy OK ({time.time()-t:.0f}s)")
