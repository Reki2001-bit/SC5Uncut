#!/usr/bin/env python3
"""Gets the six "light marked" sounds out of your own copy of the Splinter Cell: Conviction
E3 prototype (May 29, 2009, Xbox 360), for the Uncut mod. No sounds come with this script.

Needs Python 3.8 or newer, and ffmpeg (installed, or ffmpeg.exe next to this script).

Put this script, install_carry.py and your prototype's folder into Conviction's main
folder and run this script. In a terminal you can also name the folders:

    python extract_e3_sounds.py "PROTOTYPE FOLDER" "GAME FOLDER/src/system"

The second folder is where conviction_game.exe is. Without it, the sounds go to the current folder.
Either way they end up in a folder called uncut_sounds. The prototype itself is only read.
"""
import os, shutil, struct, subprocess, sys, tempfile, wave

sys.dont_write_bytecode = True                                    # no __pycache__ folder in the game
try:
    from install_carry import Problem, inside, own_conviction, search, start
except ImportError:
    print("Problem: install_carry.py (from the same version of the mod) must be in the same folder as this script.")
    if len(sys.argv) == 1 and sys.stdin and sys.stdin.isatty():
        input("\nPress Enter to close this window.")
    sys.exit(1)

# Play_sfx_me_select1_obj to Play_sfx_me_select6_obj
FIX = "Sounds/Xbox360/Packages/Fix.pk"
EVENTS = (0x737152, 0x737155, 0x737150, 0x73714F, 0x737153, 0x737159)


def find_package(where):
    if os.path.isfile(where):
        return where
    if not os.path.isdir(where):
        raise Problem("There is no such folder: " + where)
    for folder, _, files in os.walk(where):
        # there is a second Fix package with speech, in a folder of its own; this one is in "Packages"
        if os.path.basename(folder).lower() == "packages":
            for name in files:
                if name.lower() == "fix.pk":
                    return os.path.join(folder, name)
    raise Problem("Could not find Sounds/Xbox360/Packages/Fix.pk in: " + where +
                  "\nIf your copy is a disc image or an archive, unpack it first.")


def find_ffmpeg(target):
    for folder in (os.path.dirname(os.path.abspath(__file__)), target):
        for name in ("ffmpeg.exe", "ffmpeg"):
            if os.path.isfile(os.path.join(folder, name)):
                return os.path.abspath(os.path.join(folder, name))
    found = shutil.which("ffmpeg")
    if not found:
        raise Problem("ffmpeg was not found. Install it, or put ffmpeg.exe next to this script (https://ffmpeg.org).")
    return found


class Package:
    """Index of (id, size) pairs, little endian, then the objects in the same order, big endian."""

    def __init__(self, path):
        with open(path, "rb") as f:
            self.data = f.read()
        at, last, sizes = 0x40, 0, []
        while at + 8 <= len(self.data):
            number, size = struct.unpack_from("<II", self.data, at)
            if not last < number <= 0xFFFFFF:
                break
            sizes.append((number, size))
            last = number
            at += 8
        self.where = {}
        for number, size in sizes:
            self.where[number] = (at, size)
            at += size

    def get(self, number):
        at, size = self.where.get(number, (0, 0))
        if not size or at + size > len(self.data):
            raise Problem("Sound %06X is not in this Fix.pk. Is it from the May 29, 2009 prototype?" % number)
        return self.data[at:at + size]


def as_xma(package, event):
    """The sound of an event as an XMA file, and its length in samples."""
    try:
        sound = package.get(struct.unpack_from(">I", package.get(event), 0x30)[0])
        size, = struct.unpack_from(">I", sound, 0x30)
        audio = package.get(struct.unpack_from(">I", sound, 0x44)[0])[0x28:0x28 + size]
        samples, = struct.unpack_from(">I", sound, 0x7C)
        at = sound.index(b"\x01\x65\x00\x10")                          # format 0x165 = XMA, 16 bit
        head = struct.unpack_from(">HHHHHBB", sound, at)
        stream = struct.unpack_from(">IIIIBBH", sound, at + 12)
    except (struct.error, ValueError):
        raise Problem("Sound %06X does not look as expected. Is this the May 29, 2009 prototype?" % event)
    if len(audio) != size:
        raise Problem("Sound %06X is cut off. The Fix.pk file may be damaged." % event)
    fmt = struct.pack("<HHHHHBB", *head) + struct.pack("<IIIIBBH", *stream)
    body = b"WAVEfmt " + struct.pack("<I", len(fmt)) + fmt + b"data" + struct.pack("<I", len(audio)) + audio
    return b"RIFF" + struct.pack("<I", len(body)) + body, samples


def main(args):
    if len(args) > 2 or args and args[0].startswith("-"):
        print(__doc__)
        return 0 if args[0] in ("-h", "--help") else 2
    if not args:
        root = own_conviction()
        where = ["Default/" + FIX, FIX]
        found = search(root, where, "The E3 prototype (May 29, 2009)")
        args = [next(p for p in (inside(found, w) for w in where) if p), inside(root, "src/system")]
    target = args[1] if len(args) == 2 else "."
    if not os.path.isdir(target):
        raise Problem("There is no such folder: " + target)
    ffmpeg = find_ffmpeg(target)
    path = find_package(args[0])
    print("Reading " + path)
    package = Package(path)
    out = os.path.join(target, "uncut_sounds")
    with tempfile.TemporaryDirectory() as temp:
        done = []
        for number, event in enumerate(EVENTS, 1):
            data, samples = as_xma(package, event)
            xma, wav = os.path.join(temp, "in.xma"), os.path.join(temp, "mark_light%d.wav" % number)
            with open(xma, "wb") as f:
                f.write(data)
            run = subprocess.run([ffmpeg, "-v", "error", "-nostdin", "-y", "-i", xma, "-c:a", "pcm_s16le", wav],
                                 stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            if run.returncode or not os.path.isfile(wav):
                raise Problem("ffmpeg could not convert sound %d:\n%s" % (number, run.stderr.decode(errors="replace").strip()))
            with wave.open(wav) as w:
                if abs(w.getnframes() - samples) > 4096:
                    raise Problem("Sound %d came out with the wrong length." % number)
                print("  mark_light%d.wav  %.2f s" % (number, w.getnframes() / w.getframerate()))
            done.append(wav)
        os.makedirs(out, exist_ok=True)                                # only now, when all six are fine
        for wav in done:
            shutil.copyfile(wav, os.path.join(out, os.path.basename(wav)))
    print("Done: " + os.path.abspath(out))
    if not os.path.isfile(os.path.join(target, "conviction_game.exe")):
        print("Copy the uncut_sounds folder next to conviction_game.exe (Splinter Cell Conviction/src/system).")
    return 0


if __name__ == "__main__":
    start(main)
