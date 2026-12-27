import os
import subprocess
from datetime import datetime

Import("env")  # SCons/PlatformIO внедряет env при exec скрипта

PROJECT_DIR = env["PROJECT_DIR"]
BUILD_NUM_FILE = os.path.join(PROJECT_DIR, "build_number.txt")


def base_version():
    try:
        with open(os.path.join(PROJECT_DIR, "VERSION"), "r", encoding="utf-8") as f:
            return f.read().strip() or "0.0.0"
    except Exception:
        return "0.0.0"


def read_build_number():
    try:
        with open(BUILD_NUM_FILE, "r", encoding="utf-8") as f:
            return int(f.read().strip() or "0")
    except Exception:
        return 0


# Прирост номера — сразу при загрузке скрипта (надёжно на любом количестве
# прогонов SCons). Упавшая сборка лишь «пропускает» номер — сам номер всегда
# уникален для каждого запуска, что и требует правило меняющейся версии.
NEXT_NUM = read_build_number() + 1


def _persist_build_number():
    try:
        with open(BUILD_NUM_FILE, "w", encoding="utf-8") as f:
            f.write(str(NEXT_NUM))
        print("  [version] build %d" % NEXT_NUM)
    except Exception as e:
        print("  [version] ERROR записи build_number: %s" % e)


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
short = "%s-b%03d" % (base, NEXT_NUM)
full = short + git_suffix()
ts = datetime.now().strftime("%Y-%m-%d %H:%M:%S")

env.Append(CPPDEFINES=[
    ("FW_VERSION", '\\"%s\\"' % full),
    ("FW_VERSION_SHORT", '\\"%s\\"' % short),
    ("FW_BUILD_TS", '\\"%s\\"' % ts),
    ("FW_BUILD_NUM", "%d" % NEXT_NUM),
])

_persist_build_number()
