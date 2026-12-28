"""Môi trường build cho máy này: PATH sạch, chạy mức ưu tiên thấp để máy vẫn dùng được."""
import ctypes, os, sys
H = os.path.expanduser("~")
W = os.environ.get("SystemRoot", r"C:\Windows")
os.environ["PATH"] = os.pathsep.join([
    H + r"\AppData\Local\Programs\Python\Python312", H + r"\AppData\Local\Programs\Python\Python312\Scripts",
    W + r"\system32", W, W + r"\System32\Wbem", W + r"\System32\WindowsPowerShell\v1.0",
    r"C:\Program Files\Git\cmd", r"C:\Program Files\nodejs", H + r"\AppData\Roaming\npm",
    r"C:\Program Files\CMake\bin", r"C:\Strawberry\perl\bin"])
for k in list(os.environ):
    if k.startswith("GIT_CONFIG") or k.upper() == "NODEFAULTCURRENTDIRECTORYINEXEPATH" or k in ("MSYSTEM", "SHELL", "CC", "CXX", "CMAKE_GENERATOR"):
        del os.environ[k]
os.environ.update(GIT_CONFIG_COUNT="1", GIT_CONFIG_KEY_0="core.autocrlf", GIT_CONFIG_VALUE_0="false",
                  BUILD_NUMBER="176", PYTHONIOENCODING="utf-8", PYTHONUNBUFFERED="1",
                  DEPOT_TOOLS_UPDATE="1", DEPOT_TOOLS_METRICS="0")
os.environ.setdefault("RVK_JOBS", "3")
ctypes.windll.kernel32.SetPriorityClass(ctypes.windll.kernel32.GetCurrentProcess(), 0x4000)
