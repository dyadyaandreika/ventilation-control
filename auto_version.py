import subprocess

Import("env")  # type: ignore  # переменную Import внедряет SCons при сборке


def git_version():
    try:
        out = subprocess.check_output(
            ["git", "describe", "--tags", "--always", "--dirty"],
            stderr=subprocess.DEVNULL,
        )
        return out.decode().strip()
    except Exception:
        return "no-git"


# type: ignore — переменную env внедряет SCons при сборке
env.Append(CPPDEFINES=[("FW_VERSION", '\\"%s\\"' % git_version())])  # type: ignore