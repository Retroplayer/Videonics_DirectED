"""Read one field of a Videonics video transfer using FFmpeg on PATH."""
import argparse
import re
import subprocess
from pathlib import Path

# Width, first row, first cell center, pitch, last usable pixel.
profiles = {
    "editmaker": (640, 100, 10, 27.46, 635),
    "directed119": (720, 98, 10, 30.15, 709),
    "plus365": (720, 106, 22, 30.17, 708),
    "graphics1": (720, 102, 17, 30.20, 706),
}
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("video", type=Path)
parser.add_argument("profile", choices=profiles)
parser.add_argument("seconds", type=float)
parser.add_argument("parity", type=int, choices=(0, 1))
parser.add_argument("--output", type=Path, help="save raw sampled bytes")
args = parser.parse_args()
width, top, first, pitch, right = profiles[args.profile]
frame = subprocess.check_output([
    "ffmpeg", "-v", "error", "-ss", str(args.seconds), "-i", str(args.video),
    "-frames:v", "1", "-c:v", "pgm", "-pix_fmt", "gray", "-f", "image2pipe", "-"
])
header = re.match(rb"P5\s+(\d+)\s+(\d+)\s+255\s", frame)
if not header or int(header[1]) != width:
    parser.error("missing frame or width differs from the selected transfer")
pixels = frame[header.end():]
if len(pixels) != width * int(header[2]) or int(header[2]) < top + 344:
    parser.error("incomplete frame or unsupported height")
centers = [min(right, round(first + i * pitch)) for i in range(24)]
sample = bytearray()
for y in range(top + args.parity, top + 344, 2):
    word = 0
    for x in centers:
        word = (word << 1) | (pixels[y * width + x] > 120)
    sample.extend(word.to_bytes(3, "big"))
if args.output:
    args.output.write_bytes(sample)
for match in re.finditer(rb"[ -~]{8,}", sample):
    print(f"{match.start():03X}  {match[0].decode('ascii')}")
