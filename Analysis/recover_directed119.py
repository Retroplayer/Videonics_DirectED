"""Recover the DirectED 1.19 payload from the 910 x 263 vhs-decode TBC."""
import argparse
import hashlib
from collections import Counter, defaultdict
from pathlib import Path

import numpy as np


def crc_step(value):
    for _ in range(8):
        value = ((value << 1) ^ (0x8005 if value & 0x8000 else 0)) & 0xffff
    return value


CRC_TABLE = [crc_step(i << 8) for i in range(256)]


def crc(data):
    value = 0
    for byte in data:
        value = ((value << 8) & 0xffff) ^ CRC_TABLE[(value >> 8) ^ byte]
    return value


def recover(tbc, destination):
    samples = np.memmap(tbc, dtype="<u2", mode="r")
    fields = samples.reshape(-1, 263, 910)
    centers = 149 + 32 * np.arange(24)
    copies = defaultdict(Counter)
    final_indices = Counter()
    first = {}
    rejected = Counter()
    for number, field in enumerate(fields):
        header = np.packbits(field[17:20, centers] > 35000, axis=1).ravel()
        marker, _, _, low, flags, _ = map(int, header[:6])
        if marker != 0x80 or flags & 0xE8 != 0xC0:
            continue
        if crc(header[:6].tobytes()) != int.from_bytes(header[6:8].tobytes(), 'big'):
            rejected['header'] += 1
            continue
        index = low | ((flags & 1) << 8) | ((flags & 0x10) << 5)
        if flags & 2:
            final_indices[index] += 1
        rows = field[71:243, centers]
        record = np.packbits(rows > 35000, axis=1).tobytes()
        if crc(record[:512]) != int.from_bytes(record[512:514], 'big'):
            rejected['payload'] += 1
            continue
        first.setdefault(index, (number, record))
        copies[index][record] += 1
    if len(final_indices) != 1:
        raise ValueError(f"Conflicting or missing final block: {final_indices}")
    last = next(iter(final_indices))
    if set(copies) != set(range(last + 1)):
        raise ValueError("Block coverage does not agree with the end marker")
    image = bytearray()
    counts = []
    identifiers = []
    for index in range(last + 1):
        variants = copies[index]
        number, best = first[index]
        count = variants[best]
        total = sum(variants.values())
        image.extend(best[:512])
        counts.append((count, total))
        identifiers.append(f"{index},{number},{len(variants)},{count},{total},{best[512:].hex()},{hashlib.sha256(best[:512]).hexdigest()}")
    destination.write_bytes(image)
    destination.with_suffix(".csv").write_text(
        "block,first_valid_field,valid_variants,matching_fields,total_fields,trailing_bytes,payload_sha256\n"
        + "\n".join(identifiers) + "\n", encoding="ascii")
    print(f"{len(fields)} fields; {last+1} blocks; {len(image)} bytes")
    print("CRC failures:", rejected, "variable blocks:", [i for i in copies if len(copies[i]) > 1])
    print("Final flags:", final_indices)
    print("Matching / total:", Counter(counts))
    print("SHA-256:", hashlib.sha256(image).hexdigest())
    print("Entry bytes:", image[256:272].hex(" "))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tbc", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    recover(args.tbc, args.output)

