#!/usr/bin/env python3
"""Adds two interrogation moves to Splinter Cell: Conviction, for the Uncut mod: the kick
that sends a guard flying, and going from a human shield back to interrogating.

The moves are made on your PC from your own copy of Splinter Cell: Conviction. No game
files come with this script, and no other game is needed.

Needs Python 3.8 or newer, and install_carry.py and install_throws.py in the same folder
as this script. Close the game first. It takes a few seconds.

Put the three scripts into Conviction's main folder and run this one. Run it again to
remove the moves. In a terminal you can also name the folder:

    python install_moves.py "CONVICTION FOLDER"
    python install_moves.py --undo "CONVICTION FOLDER"

What it changes in Conviction:
  data/AnimationsBundle/Pc/Auto/Common/Animations.bundle      4 animations added
  data/AnimationsBundle/Pc/OnDemand/Common/Animations.bundle  4 animations added
--undo takes these 4 out again. The moves of the other two scripts are left alone, and it
does not matter in which order you run them.
"""
import math, os, struct, sys

sys.dont_write_bytecode = True                                    # no __pycache__ folder in the game
try:
    from install_carry import (IDLE, MOVES, Clip, Problem, add_to_bundle, ask_undo, blocks, check, clamp, events, fields,
                               find_conviction, nlerp, own_conviction, read, read_bundle, remove_from_bundle, smooth, start, write)
    from install_throws import LEVEL, RELEASE, WAITING, fill, load
except ImportError:
    print("Problem: install_carry.py and install_throws.py (from the same version of the mod) must be in the same folder as this script.")
    if len(sys.argv) == 1 and sys.stdin and sys.stdin.isatty():
        input("\nPress Enter to close this window.")
    sys.exit(1)

SHARED = "data/AnimationsBundle/Pc/OnDemand/OnDemand/Animations.bundle"
KICK, KICK_MARK = (0x23281005, 0xF8DB1834), 0x00D00C51            # Sam, guard; new number = old number ^ mark
SHIELD, SHIELD_MARK = (0x08057FFF, 0x0D6F7A95), 0x00CA2217        # from the hold into the human shield
LEAD = 1.88 - 1.57                                                # the foot lands 1.88 s into the kick, the release lets him go limp at 1.57 s
DOWN = 2.30                                                       # Sam's foot is down again
AHEAD, SIDE, UP, TURN = (1, 0x3f030003), (1, 0x3f040003), (1, 0x3e050003), (2, 0x3e010004)


def make_kick(side, kick, release, waiting):
    """The first half of the game's own kick, as long as its release; after it Sam gets back into the pose the release ends in."""
    k, rel, wait = Clip(kick), Clip(release), Clip(waiting)
    if not k.bones == rel.bones == wait.bones:
        raise ValueError("different skeletons")
    last = DOWN if side == 0 else 2.08                            # the guard is limp by then
    end = rel.pose(rel.length - .02)

    def mix(a, b, u):
        return [nlerp(p, q, u) for p, q in zip(a[0], b[0])], [p + (q - p) * u for p, q in zip(a[1], b[1])]

    def pose(t):
        x = k.pose(min(t + LEAD, last))
        if t < .3:
            return mix(wait.pose(t), x, smooth(t / .3))
        if side == 0 and t + LEAD > DOWN:
            return mix(x, end, smooth(clamp((t + LEAD - DOWN) / .7)))
        return x

    raw = {}
    for section, p, kind, _ in blocks(kick):
        if section in (1, 2, 4):
            n, rate = struct.unpack_from("<HH", kick, p * 4 + 8)
            if n:
                raw[section, kind] = (struct.unpack_from(("<%dH" if kind >> 16 == 0x3e01 else "<%df") % n, kick, p * 4 + 12), rate)

    def path(key, t):
        if key not in raw:
            if key[0] != 4:
                raise ValueError("a track is missing in the kick")
            return None
        v, rate = raw[key]
        f = min(min(t + LEAD, last) * rate, len(v) - 1)
        i = int(f)
        return v[i] + (v[min(i + 1, len(v) - 1)] - v[i]) * (f - i)

    ev = []
    for e in events(kick)[1]:                                     # not the wall he would hit, not the punch after it
        at, = struct.unpack("<f", struct.pack("<I", e[0]))
        if at < (DOWN if side == 0 else 2.0):
            ev.append(struct.unpack("<I", struct.pack("<f", max(0, at - LEAD))) + e[1:])
    return fill(release, KICK[side] ^ KICK_MARK, pose, path, ev)


def backwards(x, number):
    """The same animation from its end to its beginning"""
    c = Clip(x)
    b = bytearray(x)
    struct.pack_into("<I", b, 8, number)
    steps = fields(x)[10]
    if struct.unpack_from("<2I", x, steps * 4) != (0, 0):
        raise ValueError("unexpected steps in the animation")
    T = {}
    for section, p, kind, _ in blocks(x):
        if section > 4:
            continue
        n, rate = struct.unpack_from("<HH", x, p * 4 + 8)
        if n:
            if n != c.keys or rate != c.rate or abs((n - 1) / rate - c.length) > 1e-3:
                raise ValueError("unexpected keys in the animation")
            form = "<%dH" % n if kind >> 16 == 0x3e01 else "<%df" % n
            T[section, kind] = (p, form, list(struct.unpack_from(form, x, p * 4 + 12))[::-1])
    # the path begins at 0, in the direction he then faces
    X, Y, Z, W = (T[k][2] for k in (AHEAD, SIDE, UP, TURN))
    x0, y0, z0, w0 = X[0], Y[0], Z[0], W[0]
    turn = w0 * math.tau / 65536
    cs, sn = math.cos(turn), math.sin(turn)
    moved = [(p - x0, q - y0) for p, q in zip(X, Y)]
    X[:] = [p * cs + q * sn for p, q in moved]
    Y[:] = [q * cs - p * sn for p, q in moved]
    Z[:] = [v - z0 for v in Z]
    W[:] = [(v - w0) & 0xffff for v in W]
    for p, form, v in T.values():
        struct.pack_into(form, b, p * 4 + 12, *v)
    for i in range(c.keys):
        j = c.keys - 1 - i
        b[c.at + i * c.stride:c.at + (i + 1) * c.stride] = x[c.at + j * c.stride:c.at + (j + 1) * c.stride]
    times = struct.unpack_from("<%df" % c.fkeys, x, c.fat - 4 * c.fkeys)
    struct.pack_into("<%df" % c.fkeys, b, c.fat - 4 * c.fkeys, *[max(0, times[-1] - v) for v in times[::-1]])
    for i in range(c.fkeys):
        j = c.fkeys - 1 - i
        b[c.fat + i * c.fsize:c.fat + (i + 1) * c.fsize] = x[c.fat + j * c.fsize:c.fat + (j + 1) * c.fsize]
    check(bytes(b))
    return bytes(b)


def make(shared, level):
    out = {k ^ KICK_MARK: make_kick(side, shared[k], level[RELEASE[side]], level[WAITING[side]]) for side, k in enumerate(KICK)}
    out.update({k ^ SHIELD_MARK: backwards(shared[k], k ^ SHIELD_MARK) for k in SHIELD})
    if set(out) != MOVES:
        raise ValueError("wrong set of moves")
    return out


# ---------------------------------------------------------------- install and undo

def without_moves(path):
    """(the file without the moves, whether any of them were in it)"""
    now = read(path)
    if not MOVES & set(read_bundle(now)):
        return now, False
    return remove_from_bundle(now, MOVES), True


def install(conviction):
    system, paths = find_conviction(conviction)
    root = os.path.dirname(os.path.dirname(system))
    print("Conviction: " + root)
    shared, level = load(root, SHARED, KICK + SHIELD), load(root, LEVEL, RELEASE + WAITING)
    print("Making the moves")
    new = make(shared, level)
    result = []
    for path in paths:
        b, _ = without_moves(path)
        before = read_bundle(b)
        if IDLE not in before:
            raise Problem("Conviction's file does not have all the moves. Let Steam or Ubisoft Connect check its files.")
        label = before[IDLE][12:16]
        mine = {k: x[:12] + label + x[16:] for k, x in new.items()}
        r = add_to_bundle(b, mine, IDLE)
        after = read_bundle(r)
        if any(after.pop(k) != x for k, x in mine.items()) or after != before or remove_from_bundle(r, MOVES) != b:
            raise ValueError("the originals would have changed")
        result.append(r)
    print("Writing:")
    for path, r in zip(paths, result):
        write(path, r)
        print("  " + path)
    print("Done: %d animations added, everything else unchanged." % len(new))


def undo(conviction):
    _, paths = find_conviction(conviction)
    source = [without_moves(p) for p in paths]
    for path, (b, had) in zip(paths, source):
        if had:
            write(path, b)
    print("Done: the moves are gone." if any(h for _, h in source) else "Nothing to do: the moves are not installed.")


def main(args):
    if args in ([], ["--undo"]):
        root = own_conviction()
        if args or (any(without_moves(p)[1] for p in find_conviction(root)[1]) and ask_undo("The kick and shield moves")):
            undo(root)
        else:
            install(root)
    elif len(args) == 2 and args[0] == "--undo":
        undo(args[1])
    elif len(args) == 1 and not args[0].startswith("-"):
        install(*args)
    else:
        print(__doc__)
        return 0 if args[0] in ("-h", "--help") else 2
    return 0


if __name__ == "__main__":
    start(main)
