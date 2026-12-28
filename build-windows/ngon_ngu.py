"""python ngon_ngu.py: chép bản dịch của 6 ngôn ngữ chính từ web-apps vào bản đã build (thay cho build lại cả phần web)."""
import json, os
S = r"C:\oo\web-apps\apps"; n = 0
for r in (r"js\onlyoffice\desktop", r"win_64\onlyoffice\DesktopEditors\editors"):
    for a in ("documenteditor", "spreadsheeteditor", "presentationeditor", "pdfeditor", "visioeditor"):
        for l in ("vi", "en", "zh", "zh-tw", "ko", "ja"):
            d = rf"C:\oo\build_tools\out\{r}\web-apps\apps\{a}\main\locale"
            if not os.path.isdir(d): print("khong co", d); continue
            t = json.load(open(rf"{S}\{a}\main\locale\{l}.json", encoding="utf-8-sig"))
            open(rf"{d}\{l}.json", "w", encoding="utf-8", newline="\n").write(json.dumps(t, ensure_ascii=False, separators=(",", ":"))); n += 1
print(f"##### {n} file ngon ngu")
