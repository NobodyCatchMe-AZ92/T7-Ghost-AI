"""Build the public release zip (docs/MAINTAINING.md "Releasing", step 3) from the repository + the installed Ghost data.

  py -I tools/release/package.py <version> <out.zip>
  e.g. py -I tools/release/package.py 2.0a "..\\t7ghost-releases\\T7-Single-Player-Expansion-v2.0a.zip"

No top folder: the zip opens straight onto Win64, the readmes and ADDONS.md (author 2026-12-25). Every file is listed below on purpose: nothing is
copied from the installed t7ghost folder except the Ghost data (framedata.txt, walls.txt, profiles, the shipped
combo files) - logs, saves, progress, caches, probes and the author's own settings never ship.
"""
import fnmatch, os, sys, zipfile

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
W64 = os.path.normpath(os.path.join(REPO, r"..\..\TEKKEN 7\TekkenGame\Binaries\Win64"))
T7G = os.path.join(W64, "t7ghost")
D = lambda *p: os.path.join(REPO, "dist", *p)

entries = []  # (source path, path in the zip)


def add(src, arc):
    assert os.path.isfile(src), "missing: " + src
    entries.append((src, arc))


def add_tree(src, arc, skip=()):
    assert os.path.isdir(src), "missing folder: " + src
    for root, dirs, files in os.walk(src):
        dirs.sort()
        for f in sorted(files):
            rel = os.path.relpath(os.path.join(root, f), src).replace(os.sep, "/")
            if any(fnmatch.fnmatch(rel, s) for s in skip):
                continue
            add(os.path.join(root, f), arc + "/" + rel)


def main():
    ver, out = sys.argv[1], sys.argv[2]
    # top: the readmes
    add(os.path.join(REPO, "CHANGELOG.md"), "CHANGELOG.md")
    add(D("README.txt"), "README.txt")
    add(D("README_Data_Recorders.txt"), "README_Data_Recorders.txt")
    add(D("THIRD_PARTY_LICENSES.txt"), "THIRD_PARTY_LICENSES.txt")
    add(os.path.join(REPO, "docs", "ADDONS.md"), "ADDONS.md")
    # Win64: the public DLL, the Jukebox, the stage folder
    add(os.path.join(REPO, "build", "public", "dinput8.dll"), "Win64/dinput8.dll")
    note = "!PUT CUSTOM SONGS HERE - YOU CAN CREATE SUB-FOLDERS TO ORGANIZE YOUR SONGS, TOO.txt"
    add(os.path.join(W64, "Jukebox Songs", note), "Win64/Jukebox Songs/" + note)
    add(os.path.join(W64, "t7jukebox", "Jukebox Background.usm"), "Win64/t7jukebox/Jukebox Background.usm")
    add_tree(D("Custom Stage Framework"), "Win64/Custom Stage Framework")
    # Win64/t7ghost: settings + the Ghost data
    g = "Win64/t7ghost/"
    add(D("t7ghost.ini"), g + "t7ghost.ini")
    add(D("learned_framedata.txt"), g + "learned_framedata.txt")
    add(os.path.join(T7G, "framedata.txt"), g + "framedata.txt")
    add(os.path.join(T7G, "walls.txt"), g + "walls.txt")
    prof = os.path.join(T7G, "profiles")
    for f in sorted(os.listdir(prof)):
        if f.endswith(".t7p") or f == "index.txt":
            add(os.path.join(prof, f), g + "profiles/" + f)
    com = os.path.join(T7G, "combos")
    for f in sorted(os.listdir(com)):
        if any(fnmatch.fnmatch(f, p) for p in ("routes_*.txt", "punishes_*.txt", "taunts_*.txt", "walls_*.txt")) and "candidates" not in f:
            add(os.path.join(com, f), g + "combos/" + f)
    for d in ("warmup", "teambattle", "tournament", "lifebars", "skins"):
        add_tree(D(d), g + d)
    # the machine: every file of dist/machine (never the run-time paks)
    add_tree(D("machine"), g + "machine", skip=("machine_stage*.pak", "machine_hud.pak", "probe/*"))
    # add-ons: the folder's readme + the pre-installed samples and the examples (build.bat makes them)
    add(D("!ADD-ONs", "README.txt"), g + "!ADD-ONs/README.txt")
    ship = os.path.join(REPO, "build", "addon_plugins", "ship")
    for d in sorted(os.listdir(ship)):
        add_tree(os.path.join(ship, d), g + "!ADD-ONs/" + d)

    names = [a for _, a in entries]
    assert len(names) == len(set(n.lower() for n in names)), "duplicate path"
    tmp = out + ".part"
    with zipfile.ZipFile(tmp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for src, arc in entries:
            z.write(src, arc)
    with zipfile.ZipFile(tmp) as z:
        bad = z.testzip()
        assert bad is None, "zip test failed at " + bad
    os.replace(tmp, out)
    total = sum(os.path.getsize(s) for s, _ in entries)
    print("%s: %d files, %.1f MB unpacked, %.1f MB zip (v%s)" % (out, len(entries), total / 1e6, os.path.getsize(out) / 1e6, ver))
    with open(out[:-4] + " - file list.txt", "w", encoding="utf-8", newline="\r\n") as f:
        f.write("\n".join(names) + "\n")


if __name__ == "__main__":
    main()
