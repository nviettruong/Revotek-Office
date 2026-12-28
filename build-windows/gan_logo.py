"""python gan_logo.py: đưa logo Revotek (thuong-hieu/logo-revotek.svg) vào mọi chỗ của C:\\oo\\desktop-apps.
Chạy xong phải build lại (login.py, native.py 41 43)."""
import glob, os, re, subprocess, sys, tempfile
from PIL import Image
D = r"C:\oo\desktop-apps"
SVG = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "thuong-hieu", "logo-revotek.svg")
EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
p = re.findall(r'<path d="([^"]+)"', open(SVG, encoding="utf-8").read())
assert len(p) == 9, len(p)
REVO, TEK, NET = p[:4], p[4:7], p[7]                       # bỏ chữ "tm": quá nhỏ để đọc
G, O, N = re.findall(r'<g fill="(#\w+)"', open(SVG, encoding="utf-8").read())[:3]
NOTE = "    <!-- Revotek logo, drawn by Revotek. Not part of the original ONLYOFFICE software. -->\n"

def paths(ds, c): return f'<g fill="{c}" fill-rule="evenodd">' + "".join(f'<path d="{d}"/>' for d in ds) + "</g>"
def word(x, y, w, dark=False):                              # logo đầy đủ, khung gốc 1562 x 546
    return f'<g transform="translate({x:g} {y:g}) scale({w/1562:.5f}) translate(-60 -60)">' + paths(REVO, "#9CCBAE" if dark else G) + paths(TEK, O) + paths([NET], N) + "</g>"
def mark(x, y, s, tile=True):                               # biểu tượng vuông: chữ R và nét cong
    t = '<rect x="8" y="8" width="496" height="496" rx="96" fill="#FFFFFF" stroke="#C9D3CD" stroke-width="12"/>' if tile else ""
    return (f'<g transform="translate({x:g} {y:g}) scale({s/512:.5f})">' + t
        + '<g transform="translate(102 62) scale(1.17) translate(-60 -70)">' + paths(REVO[:1], G) + "</g>"
        + '<g transform="translate(58 374) scale(.338) translate(-451 -373)">' + paths([NET], O) + "</g></g>")
def svg(w, h, body): return f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}" fill="none" xmlns="http://www.w3.org/2000/svg">\n{NOTE}    {body}\n</svg>\n'
def save(f, s): open(os.path.join(D, f), "w", encoding="utf-8", newline="\n").write(s)
tmp = tempfile.mkdtemp()
def render(w, h, body, k):                                  # vẽ lớn gấp k lần rồi thu nhỏ khi dùng
    a, b = os.path.join(tmp, "a.html"), os.path.join(tmp, "a.png")
    open(a, "w", encoding="utf-8").write(f'<style>body{{margin:0}}svg{{display:block}}</style><svg width="{w*k}" height="{h*k}" viewBox="0 0 {w} {h}" xmlns="http://www.w3.org/2000/svg">{body}</svg>')
    subprocess.run([EDGE, "--headless", "--disable-gpu", "--hide-scrollbars", "--default-background-color=00000000", f"--user-data-dir={tmp}\\e",
        f"--window-size={w*k},{h*k}", f"--screenshot={b}", "file:///" + a.replace("\\", "/")], capture_output=True, timeout=60)
    im = Image.open(b).convert("RGBA"); im.load(); os.remove(b)
    assert im.size == (w*k, h*k), im.size
    return im
def fit(im, size): return im.resize(size, Image.LANCZOS)

I = "win-linux/res/icons/"
head = lambda dark: word(13.9, 0, 57.2, dark)               # 85 x 20, thanh tiêu đề
for n, dark in (("logo", False), ("logo_light", False), ("logo_dark", True)): save(I + n + ".svg", svg(85, 20, head(dark)))
for n, dark in (("logo_light", False), ("logo_dark", True)):
    big = render(85, 20, head(dark), 16)
    for f in glob.glob(os.path.join(D, I, n + "*.png")):
        w, h = Image.open(f).size; k = h / 20
        fit(big, (round(85*k), h)).crop((0, 0, w, h)).save(f)
save(I + "splash.svg", svg(500, 250, '<path d="M0 0H500V250H0Z" fill="#FFFFFF"/><path d="M.5 .5H499.5V249.5H.5Z" stroke="#ACACAC"/>' + word(100, 72.5, 300)))
save("common/loginpage/res/img/idx-logo.svg", svg(52, 45, mark(3.5, 0, 45)))
m = render(512, 512, mark(0, 0, 512), 2)
fit(m, (64, 64)).save(os.path.join(D, I, "app-icon_64.png"))
for f in (I + "desktopeditors.ico", "win-linux/extras/projicons/res/icons/desktopeditors.ico"):
    fit(m, (256, 256)).save(os.path.join(D, f), sizes=[(s, s) for s in (16, 20, 24, 32, 40, 48, 64, 128, 256)])
for t, dark in (("Light", False), ("Dark", True)):          # hình của bộ cài
    big = render(164, 314, word(17, 134, 130, dark), 6)
    for f in glob.glob(os.path.join(D, "package/inno/res", f"WizImage-{t}-*.png")): fit(big, Image.open(f).size).save(f)
    for f in glob.glob(os.path.join(D, "package/inno/res", f"WizSmallImage-{t}-*.png")): fit(m, Image.open(f).size).save(f)
print("##### gan_logo OK")
