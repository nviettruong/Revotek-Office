"""python bo_cai.py [nhanh]: tạo bộ cài từ bản đã build. "nhanh": nén ít, chỉ để thử.
RVK_BAN: số bản thử trong tên file. RVK_NGUON: thư mục chứa bản sao "desktop" để đóng gói thay cho bản trong build_tools.
File ngôn ngữ Vietnamese.isl, ChineseSimplified.isl đặt trong C:\\oo\\bo-cai\\ngon-ngu."""
import glob, os, re, shutil, subprocess, sys, time
VER = "10.0.0.176"; T = r"C:\oo\bo-cai"; INNO = r"C:\oo\desktop-apps\package\inno"
OUT = r"C:\oo\build_tools\out\win_64\onlyoffice\DesktopEditors"
ISCC = r"C:\Program Files (x86)\Inno Setup 6\ISCC.exe"
fast = "nhanh" in sys.argv; lang = os.environ.get("RVK_LANG_DIR", T + r"\ngon-ngu")
for f in ("Vietnamese.isl", "ChineseSimplified.isl"):
    if not os.path.exists(os.path.join(lang, f)): sys.exit(f"Thiếu {f} trong {lang}")
N = os.environ.get("RVK_NGUON", T + r"\nguon"); os.makedirs(N, exist_ok=True)
if "RVK_NGUON" in os.environ: OUT = N + r"\desktop"
elif not os.path.exists(N + r"\desktop"): subprocess.run(["cmd", "/c", "mklink", "/J", N + r"\desktop", OUT], check=True, stdout=subprocess.DEVNULL)
vc = sorted(glob.glob(r"C:\Program Files (x86)\Microsoft Visual Studio\2019\*\VC\Redist\MSVC\v142\vc_redist.x64.exe"))[-1]
shutil.copy(vc, T); open(T + r"\package.config", "w").write("package=exe\n")
name = f"RevotekOffice-{VER}-x64" + ("-nhanh" if fast else "-ban-thu-" + os.environ.get("RVK_BAN", "5"))
# Lấy lại các file chép tay từ mã nguồn, tránh đóng gói bản cũ (đã có lần app.ico còn hình "R?").
D = r"C:\oo\desktop-apps"
for src, dst in ((r"win-linux\res\icons\desktopeditors.ico", "revotek.ico"), (r"common\loginpage\deploy\index.html", "index.html"),
                 (r"win-linux\build\win_64\DesktopEditors.exe", "editors.exe"), (r"win-linux\extras\projicons\build\win_64\projicons.exe", "DesktopEditors.exe"),
                 (r"win-linux\extras\update-daemon\build\win_64\updatesvc.exe", "updatesvc.exe")):
    shutil.copy(os.path.join(D, src), os.path.join(OUT, dst))
t = time.time()
a = [ISCC, "/Q", f"/DVERSION={VER}", "/DARCH=x64", f"/DBUILD_DIR={N}", rf"/DPACKAGE_CONFIG={T}\package.config", rf"/DVC_REDIST={T}\vc_redist.x64.exe",
     f"/DLANG_DIR={lang}", f"/DOUTPUT_DIR={T}", f"/DOUTPUT_FILE={name}"] + (["/DFAST_BUILD"] if fast else []) + ["common.iss"]
r = subprocess.run(a, cwd=INNO, capture_output=True, text=True, encoding="utf-8", errors="replace")
print((r.stdout + r.stderr)[-3000:])
if r.returncode: sys.exit("##### bo_cai LOI")
f = rf"{T}\{name}.exe"; print(f"##### bo_cai OK {f} {os.path.getsize(f)/2**20:.0f} MB ({time.time()-t:.0f}s)")
