# EM-1 boot ROM and Videonics tape transfers
## Reproducible findings

The EM-1 NTSC IRMR0010-01 dump is 8192 bytes. SHA-256 is 45ef8d71581c00fb97f32afe76a59f997f198e8ba47398d2c6c9d71c0d9c03c6. Offsets below are hexadecimal file offsets. The ROM reset-vector jump targets 8000:0000. The included listing covers selected reachable routines and a separate command reader.

| ROM offsets | Operation |
|---|---|
| 086C–0891 | Reads port 78h bit 7, tests a flag in a byte-swapped input word, and accepts a repeated or incrementing word relative to the previous value. Stores the test outcome at DS:010F. |
| 08C2–08F9 | Uses byte [0102] modulo seven to place [0105] into [0106..010C]. Sets bits 1 through 7 of [010E] as slots arrive. At FEh it computes XOR of the seven bytes via 0C11. Physical recording lines supplying these fields are unknown. |
| 0D30–0D55 | Initial loader waits on [006F] and the FEh presence mask, then passes [0106] in DL to 019D. |
| 092B–097F | In receive state 1, requires [010F] and (high byte of [0103] AND E8h) equal to C0h. Routine 0C8C forms a ten-bit index from bits 0–8 and 12 of the word. Bit 9 flags an index to save at [000E]. It consults the completion map before scheduling a new block. |
| 0981–0999 and 06C3–0733 | Computes destination segment as [0008] + index * 20h with zero offset, and requests 0200h bytes. Programs count minus one into ports 82h/83h and a linear address into 84h–86h. This is a DMA-style transfer. |
| 09BC–09CA and 0D72–0D8A | Records receipt in the map. Once [000E] is nonzero, tests all entries from that final index down through zero before taking the completion branch. The map can pack two entries per byte. |
| 0E64–0E9F | Clears the first 0100h bytes at the load base and constructs a PSP-like prefix, including bytes copied from ROM at 0EA0 and 0EAA. Pushes the load segment and offset 0100h, then uses RETF to enter the loaded program. This helps locate the executable entry in a future reconstruction. |
| 0D8D–0E40 | Separate polled input path through ports 60h/61h recognizes ASCII H, G, L. L takes offset, relative segment, and length as three little-endian words, verifies a repeated copy of all three, receives data, and compares an XOR byte. G branches to the shared handoff. Activation route and connector are unresolved. These command bytes are unverified for the videotape transport. |

## Active-picture measurements

FFmpeg frame extraction and a fixed grid sampler recover software text from the picture itself. Read 24 cell centers per row, white as one, leftmost bit first, three bytes per row. Read alternating raster rows separately. These are empirically successful coordinates for specific transfers, including material tagged progressive. The 172-row window yields 516 sampled bytes. The firmware requests 512 bytes. Alignment of those two quantities, framing, and any extra lines require further validation.

| Source | Verified result |
|---|---|
| getting-started_20201029.zip / directED.mp4 | Video EditMaker startup tape. At 41 s, odd rows contain the product name and strings for tapes, movies, scenes, productions, and graphics. Some words show bit errors. |
| videonics-direct-ed-1-19-getting-start-ed-80502-1988-vhs.zip / MOV | DirectED 1.19. At 40 s, even rows contain the instructions for inserting the startup tape, rewinding, and playing the main VCR. |
| Reference/Videonics/Videonics.mov | Title identifies DirectED PLUS 3.65. At 160 s, odd rows contain the title/graphic copy, view, and remove menus. |
| videonicsgraphicslibrary6pack.zip | Inspected the six original MOV transfers at 3 and 40 s. Library 1 identifies version 1.03. Libraries 2–5 and Americana show 1.01. Each shows an active-picture data region. Library 1 at 134 s yields a runtime error string. Asset boundaries and graphic encoding remain open. |

To reproduce on Windows, extract the named video from its ZIP and run the following with FFmpeg on PATH.

    python read_video_field.py directED.mp4 editmaker 41 1 --output field.bin

Other profiles and examples are directed119 at 40 s parity 0, plus365 at 160 s parity 1, and graphics1 at 134 s parity 1. Output offsets refer to the beginning of the sample window. Some cells near the cropped edges, inter-field mixing and analog distortion can affect reads. The sampler does not perform error correction or reconstruct a boot image.

The remaining reconstruction problem is to identify the recorded counterparts of the descriptor and block index, align exactly 512 bytes per block, and validate copies across repeated transmissions. The RF/VBI-inclusive capture was not present as an LDF or MKV in Reference at inspection. All results above use existing video transfers and the physical EPROM dump.

## DirectED 1.19 full-field capture and reconstruction

The completed archive includes the RF LDF, 910 × 263 × 16-bit NTSC TBC fields, metadata, and a lossless full-height FFV1 rendering. The TBC contains 11,533 fields. All coordinates below use zero-based indices into the TBC. The TBC retains horizontal blanking. Coordinates differ from the cropped MOV and MKV.

The recovery script samples 24 cells at x = 149 + 32i. Rows 17–19 hold a six-byte header, a two-byte big-endian CRC, and a spare byte. Rows 71–242 hold 512 payload bytes, a two-byte big-endian CRC, and two trailing bytes. Both CRCs are MSB-first polynomial 0x8005, initial value 0, no final XOR. In sampled seven-field windows, the descriptor assembled using the EM-1 ROM rule is 01 00 00 00 00 00 01, with XOR zero.

All 413 indices from 0 through 412 passed both CRC tests. The final-index flag was present in 24 valid headers, always for index 412. The fixed-grid reader discarded 1 candidate with a bad header CRC and 159 with a bad payload CRC. Every index had a clean alternative. Only index 264 had differing CRC-valid records. The extractor chooses the earliest valid field for each index and records its zero-based field number in the CSV. The entire 512-byte payload for each block is preserved, including the prefix in block 0. No reordering or repair occurs within the selected records.

The result, DirectED-1.19.bin, is 211,456 bytes. SHA-256 is 5b912b44ead77085e66e3681f6389e6a9f298022f62546e0ffca73afa159724e. The first instruction at file offset 0100h is E9 87 2B, a near jump to 2C8Ah. This agrees with the entry offset predicted independently from the EM-1 loader. Physical replay and cross-model boot compatibility remain untested.

Reproduce with Python and NumPy using recover_directed119.py input.tbc output.bin. The adjacent CSV lists the selected field, observed variants, counts and hash for each block.
