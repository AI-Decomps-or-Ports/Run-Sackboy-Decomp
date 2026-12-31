#!/usr/bin/env python3
"""Shows which source file of the original each function was in, and compares that with our files.

How the borders are known: the linker puts the functions of one source file next to each other. First come its
normal functions, in the order of the source, then its inline functions (weak symbols) that no earlier file has brought
already. So a normal function after an inline one starts a new file. Other signs: every file has at most one block of
private variables per section, a file with vector constants starts at a multiple of 16, and the files of one folder are
in alphabetical order.

usage: tools/file_map.py              the map, with the source files of ours that lie in each part
       tools/file_map.py --check      what is in another file or in another order than in the original"""
import bisect
import glob
import os
import sys

import verify

# (first address, name, how sure the border is: 3 certain, 2 likely, 1 a guess)
# The names are guesses from the classes and from the alphabetical order; the original names are not in the library.
FILES = [
    (0x4A44C, "AsyncFile", 3), (0x4C5EC, "BezierMesh", 3), (0x4CD50, "FreeTypeFont", 3),
    (0x4ED44, "FreeTypeFormat", 3), (0x4F480, "(FreeType and libjpeg)", 3), (0x10B958, "GetLoc", 3),
    (0x10C718, "JPG", 3), (0x10CA58, "RemoteConfig", 3), (0x10CFAC, "Ribbon", 2), (0x10D5F0, "VeryRandom", 3),
    (0x10D93C, "DailyPlayTime", 3), (0x10E410, "Analytics", 3), (0x10E744, "AudioFX", 2), (0x10E8F0, "FrontEnd", 3),
    (0x115C70, "AppMain", 3), (0x17E7E0, "Game", 3), (0x184394, "GameCamera", 3), (0x1843D8, "GameConfig", 2),
    (0x1866C0, "GameMission", 3), (0x186990, "IntroStickers", 3), (0x18730C, "Leaderboard", 2),
    (0x188070, "LeaderboardMain", 3), (0x188E00, "LeaderboardManager", 3), (0x189080, "Negativitron", 2),
    (0x18AA70, "Parallax", 3), (0x18B8C0, "Player", 3), (0x198E60, "PlayerAnim", 3), (0x1992A0, "Prefab", 3),
    (0x19C2C0, "PrefabProps", 3), (0x1A0860, "PrefabRender", 3), (0x1A1FB0, "StickerBook", 3),
    (0x1A21C0, "Tether", 3), (0x1A2C10, "ToolTipManager", 2), (0x1A354C, "VoucherServiceURL", 2),
    (0x1A3FC0, "World", 3), (0x1AFF50, "Audio (OpenSL)", 3), (0x1B1B94, "Jni", 3), (0x1B4080, "AndroidMain", 3),
    (0x1BAA54, "(zlib's minizip)", 3), (0x1BEED0, "android_native_app_glue", 3), (0x1C0650, "nv_dds", 2),
    (0x1C1538, "nv_apk", 2), (0x1C18F0, "Obb", 2), (0x1C19A0, "Resource", 3), (0x1C5EC0, "CompanionUtil", 3),
    (0x1C628C, "Font", 2), (0x1C6524, "GenericMesh", 2), (0x1C78EC, "Particle", 3), (0x1CB888, "PostEffects", 3),
    (0x1CC108, "PrimitiveBuffer", 2), (0x1D03F8, "Profile", 3), (0x1D0DA8, "Program", 3), (0x1D14BC, "Shaders", 3),
    (0x1D1D70, "Texture", 3), (0x1D35FC, "VertexBuffer", 2), (0x1D3F4C, "Hud", 2), (0x1D73A0, "Menu", 2),
    (0x1DB608, "Transition", 2), (0x1DBA34, "(C++ library)", 3)]


def file_of(address):
    return max(bisect.bisect_right([f[0] for f in FILES], address) - 1, 0)


def strong_names(retail):
    symbols = retail.elf.get_section_by_name(".dynsym").iter_symbols()
    return {s.name for s in symbols if s["st_info"]["bind"] == "STB_GLOBAL"}


def ours(retail, game, strong):
    """For each of our objects: its functions in our order, as (address, is it a normal function)."""
    out = {}
    for path in sorted(glob.glob("build/*.o")):
        rows = []
        obj = verify.Obj(path)
        for name, section, start, _ in sorted(obj.functions(), key=lambda f: (f[1], f[2])):
            if name in retail.funcs and retail.funcs[name][0] in game:
                weak = any(s.name == name and s["st_info"]["bind"] == "STB_WEAK" for s in obj.syms)
                rows.append((retail.funcs[name][0], name in strong, not weak))
        out[os.path.basename(path)[:-2]] = rows
    return out


def longest_order(rows):
    """The rows that already stand in the original's order (longest increasing run)."""
    best, back = [], {}
    tails = []
    for i, a in enumerate(rows):
        k = bisect.bisect_left(tails, a)
        if k == len(tails):
            tails.append(a)
            best.append(i)
        else:
            tails[k] = a
            best[k] = i
        back[i] = best[k - 1] if k else None
    keep, i = set(), best[-1] if best else None
    while i is not None:
        keep.add(rows[i])
        i = back[i]
    return keep


def names(game, addresses):
    """The function names without their parameters."""
    return ", ".join(game[a][2].split("(")[0] for a in addresses)


def main():
    retail = verify.Retail("game/libRSBR.so")
    game = retail.game_functions()
    strong = strong_names(retail)
    objects = ours(retail, game, strong)
    if "--check" not in sys.argv:
        for i, (start, name, sure) in enumerate(FILES):
            end = FILES[i + 1][0] if i + 1 < len(FILES) else start
            inside = [a for a in game if start <= a < end]
            here = [o for o, rows in objects.items() if any(s and start <= a < end for a, s, _ in rows)]
            weak = [o for o, rows in objects.items()
                    if o not in here and rows and all(start <= a < end for a, _, _ in rows)]
            print("%06x-%06x %d %-26s %3d normal %3d inline  %s" % (
                start, end, sure, name, sum(retail.names[a][0] in strong for a in inside),
                sum(retail.names[a][0] not in strong for a in inside),
                ", ".join(here) + (" + " + ", ".join(weak) if weak else "")))
        return
    for o, rows in objects.items():
        normal = [a for a, s, _ in rows if s]
        homes = {}
        for a in normal:
            homes.setdefault(file_of(a), []).append(a)
        if len(homes) > 1:
            main_home = max(homes, key=lambda h: len(homes[h]))
            for h, addresses in homes.items():
                if h != main_home:
                    print("%s: belongs in %s: %s" % (o, FILES[h][1], names(game, addresses)))
        keep = longest_order(normal)
        moved = [a for a in normal if a not in keep]
        if moved:
            print("%s: %d of %d in another place: %s" % (o, len(moved), len(normal), names(game, moved)))
        for text, wrong in (("inline in the original", [a for a, s, d in rows if d and not s]),
                            ("a normal function in the original", [a for a, s, d in rows if s and not d])):
            if wrong:
                print("%s: %d of %d %s: %s" % (o, len(wrong), len(rows), text, names(game, wrong)))


if __name__ == "__main__":
    main()
