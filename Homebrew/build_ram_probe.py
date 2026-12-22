"""Generate the two-block RAM probe TBC using the project's 1.19 capture."""
from pathlib import Path
import argparse
import sys
import numpy as np

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "Analysis"))
from recover_directed119 import crc

folder = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description="Encode a two-block NTSC test program.")
parser.add_argument("--image", type=Path, help="1024-byte binary with entry at 0100h")
args = parser.parse_args()
if args.image:
    image_path = args.image
    image = image_path.read_bytes()
    if len(image) != 1024:
        parser.error("this two-block tape builder expects exactly 1024 bytes")
else:
    image_path = folder / "ram-probe.bin"
    image = bytearray(1024)
    code = bytes.fromhex("fa 8c c8 8e d8 bf 00 02 c6 05 55 c6 05 aa eb f8")
    image[0x100:0x100 + len(code)] = code
    image_path.write_bytes(image)
source = next((root / "Reference").rglob("DirectED_GettingStartED_1.19_80502_1988.tbc"))
fields = np.memmap(source, dtype="<u2", mode="r").reshape(-1, 263, 910)
cells = np.arange(24) * 32 + 149


def record(data, padding):
    return data + crc(data).to_bytes(2, "big") + bytes(padding)


def encode(field, y, data):
    bits = np.unpackbits(np.frombuffer(data, dtype="u1")).reshape(-1, 24)
    levels = np.where(bits, 55700, 15200)
    field[y:y + len(levels), 134:902] = np.repeat(levels, 32, axis=1)


with image_path.with_suffix(".tbc").open("wb") as out:
    # Preserve the original leader, interlace, porch and vertical sync.
    fields[:674].tofile(out)
    for n in range(360):
        field = fields[674 + n].copy()
        original = np.packbits(field[17:19, cells] > 35000, axis=1).tobytes()
        # Repeat each block twice. Retain the source field sequence and the
        # original seven-slot descriptor, which selects the allocation mode.
        block = 1 - (n // 2 % 2)
        header = original[:3] + bytes([block, 0xc0 | (block << 1), original[5]])
        encode(field, 17, record(header, 1))
        encode(field, 71, record(image[512*block:512*(block+1)], 2))
        field.tofile(out)

