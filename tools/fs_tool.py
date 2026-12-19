# Ustawia pelna sciezke do mklittlefs dla pio run -t buildfs / uploadfs.
#
# Problem: platforma pioarduino wola "mklittlefs" bez sciezki. Gdy w
# ~/.platformio/packages/tool-mklittlefs jest jeszcze stara wersja 1.x
# (np. z projektu na espressif32 6.x), nowa 3.x laduje w innym katalogu
# i pakiet nie jest widoczny -> "sh: mklittlefs: not found".
# Ten skrypt szuka binarki we wszystkich znanych miejscach i bierze
# najnowsza wersje 3.x/4.x (stara 1.x tylko gdy nie ma innej).
Import("env")
import glob
import json
import os
import stat

core = env.subst("$PROJECT_CORE_DIR") or os.path.expanduser("~/.platformio")

dirs = []
try:
    d = env.PioPlatform().get_package_dir("tool-mklittlefs")
    if d:
        dirs.append(d)
except Exception:
    pass
for base in ("packages", "tools"):
    dirs += sorted(glob.glob(os.path.join(core, base, "tool-mklittlefs*")))
dirs += sorted(glob.glob(os.path.join(core, "tools", "tool-mklittlefs*", "*")))


def version_of(d):
    for meta in (".piopm", "package.json"):
        try:
            with open(os.path.join(d, meta), encoding="utf-8") as f:
                return json.load(f).get("version", "")
        except Exception:
            pass
    return ""


def version_key(v):
    parts = []
    for p in v.split("+")[0].split("."):
        parts.append(int(p) if p.isdigit() else 0)
    return parts


found = []
seen = set()
for d in dirs:
    for name in ("mklittlefs", "mklittlefs.exe"):
        tool = os.path.join(d, name)
        if os.path.isfile(tool) and tool not in seen:
            seen.add(tool)
            found.append((version_of(d), tool))

if not found:
    print("UWAGA: nie znaleziono mklittlefs w " + os.path.join(core, "packages") + " ani " + os.path.join(core, "tools"))
else:
    found.sort(key=lambda vt: version_key(vt[0]), reverse=True)
    for v, t in found:
        print("mklittlefs znaleziony: %s (wersja %s)" % (t, v or "?"))
    good = [vt for vt in found if version_key(vt[0])[:1] >= [3]]
    version, tool = (good or found)[0]
    if os.name != "nt":
        try:
            mode = os.stat(tool).st_mode
            os.chmod(tool, mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)
        except OSError:
            pass
    env.Replace(MKFSTOOL=tool)
    print("mklittlefs uzyty: %s (wersja %s)" % (tool, version or "?"))
