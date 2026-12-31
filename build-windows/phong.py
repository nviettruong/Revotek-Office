"""python phong.py [thu-muc-DesktopEditors]: gắn Be Vietnam Pro, thay Arial Black (thiếu dấu tiếng Việt) trong mẫu slide,
rồi tạo lại mẫu và hình thu nhỏ. Không có tham số: chỉ sửa mã nguồn. Chạy lại nhiều lần không sao."""
import env, glob, os, shutil, subprocess, sys, time, zipfile
C = r"C:\oo"; P = os.path.join(os.path.dirname(os.path.abspath(__file__)), "phong-chu"); SRC = C + r"\sdkjs\slide\themes\src"; F = C + r"\core-fonts\bevietnampro"
sys.stdout.reconfigure(encoding="utf-8", line_buffering=True); OLD, NEW = b'typeface="Arial Black"', b'typeface="Be Vietnam Pro Black"'
os.makedirs(F, exist_ok=True)
for n in ("Regular", "Bold", "ExtraBold", "Black"): shutil.copy(rf"{P}\BeVietnamPro-{n}.ttf", F)
shutil.copy(P + r"\OFL.txt", F)
for p in sorted(glob.glob(SRC + r"\*.pptx")):
    with zipfile.ZipFile(p) as z: items = [(i, z.read(i)) for i in z.infolist()]
    n = sum(d.count(OLD) for i, d in items if i.filename.endswith(".xml"))
    if not n: continue
    with zipfile.ZipFile(p + ".tmp", "w", zipfile.ZIP_DEFLATED) as z:
        for i, d in items: z.writestr(i, d.replace(OLD, NEW) if i.filename.endswith(".xml") else d)
    os.replace(p + ".tmp", p); print("sửa", os.path.basename(p), n)
if len(sys.argv) < 2: sys.exit()
R = os.path.abspath(sys.argv[1]); V = R + r"\converter"; T = R + r"\editors\sdkjs\slide\themes"; t = time.time()
shutil.copytree(F, R + r"\fonts\bevietnampro", dirs_exist_ok=True); shutil.copytree(SRC, T + r"\src", dirs_exist_ok=True)
for e in ("allfontsgen", "allthemesgen"): shutil.copy(rf"{C}\core\build\bin\win_64\{e}.exe", V)
def run(*a):
    r = subprocess.run(a, cwd=V); print(os.path.basename(a[0]), r.returncode, f"{time.time()-t:.0f}s")
    if r.returncode: sys.exit("##### phong LOI")
run(V + r"\allfontsgen.exe", "--use-system=1", f"--input={R}\\fonts", f"--input={C}\\core-fonts", f"--allfonts={V}\\AllFonts.js", f"--selection={V}\\font_selection.bin")
run(V + r"\allthemesgen.exe", f"--converter-dir={V}", f"--src={T}", "--allfonts=AllFonts.js", f"--output={R}\\editors\\sdkjs\\common\\Images")
for n in ("AllFonts.js", "font_selection.bin", "fonts.log", "allfontsgen.exe", "allthemesgen.exe"):
    if os.path.exists(os.path.join(V, n)): os.remove(os.path.join(V, n))
print("##### phong OK")
