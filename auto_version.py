import os
import subprocess
from datetime import datetime

Import("env")  # type: ignore  # переменную Import внедряет SCons при сборке

PROJECT_DIR = env["PROJECT_DIR"]  # type: ignore  # SCons exec без __file__


def base_version():
    try:
        with open(os.path.join(PROJECT_DIR, "VERSION"), "r", encoding="utf-8") as f:
            return f.read().strip() or "0.0.0"
    except Exception:
        return "0.0.0"


def build_number():
    path = os.path.join(PROJECT_DIR, "build_number.txt")
    n = 0
    try:
        with open(path, "r", encoding="utf-8") as f:
            n = int(f.read().strip() or "0")
    except Exception:
        pass
    n += 1
    try:
        with open(path, "w", encoding="utf-8") as f:
            f.write(str(n))
    except Exception:
        pass
    return n


def git_suffix():
    try:
        h = subprocess.check_output(
            ["git", "rev-parse", "--short", "HEAD"], stderr=subprocess.DEVNULL
        ).decode().strip()
        dirty = subprocess.call(
            ["git", "diff-index", "--quiet", "HEAD", "--"],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        ) != 0
        return "-g%s%s" % (h, "-dirty" if dirty else "")
    except Exception:
        return ""


base = base_version()
num = build_number()
short = "%s-b%03d" % (base, num)
full = short + git_suffix()
ts = datetime.now().strftime("%Y-%m-%d %H:%M:%S")

# type: ignore — переменную env внедряет SCons при сборке
env.Append(CPPDEFINES=[  # type: ignore
    ("FW_VERSION", '\\"%s\\"' % full),
    ("FW_VERSION_SHORT", '\\"%s\\"' % short),
    ("FW_BUILD_TS", '\\"%s\\"' % ts),
])