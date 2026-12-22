# Videonics_DirectED

Hardware research and tools for recovering Videonics software from VHS and writing programs for the NEC V40-based editor. The firmware analysis covers the EM-1 NTSC boot EPROM IRMR0010-01. The complete tape reconstruction covers original DirectED 1.19.

## Recover the startup program

Download the 910 × 263, little-endian 16-bit NTSC field file named `DirectED_GettingStartED_1.19_80502_1988.tbc` from the [preserved startup tape](https://archive.org/details/direct-ed-getting-start-ed-1.19-80502-1988). From the project root, run:

```sh
python -m pip install numpy
python Analysis/recover_directed119.py path/to/DirectED_GettingStartED_1.19_80502_1988.tbc DirectED-1.19.bin
```

The decoder checks both CRCs, orders the 413 blocks by index, and writes a 211,456-byte binary and a companion CSV. The expected SHA-256 is `5b912b44ead77085e66e3681f6389e6a9f298022f62546e0ffca73afa159724e`. Block 264 had more than one CRC-valid record. The decoder selects the earliest valid copy. Compare the results with the [reference block manifest](Analysis/DirectED-1.19.csv).

## Research and tools

- [Boot ROM and tape format](Analysis/EM1-and-tape-findings.md) documents the loader, field layout, CRCs, and results from the EditMaker, DirectED PLUS, and graphics tapes. The final section gives the completed reconstruction.
- [EM-1 hardware and driver notes](Analysis/EM1-hardware-drivers.md) maps interrupt services, video descriptors, the input queue, and V40 peripherals. The [annotated loader excerpts](Analysis/EM1-loader.lst) use hexadecimal ROM file offsets.
- [Video field sampler](Analysis/read_video_field.py) uses FFmpeg on PATH to inspect the active picture of conventional video transfers. For example, run `python Analysis/read_video_field.py directED.mp4 editmaker 41 1 --output field.bin`.
- [Homebrew](Homebrew/) contains two 1 KiB diagnostic programs, their assembly sources, a small EM-1 driver include, and a two-block tape encoder. The RAM probe alternates writes to a marker byte. The display/input test draws bars and displays the latest queued key byte.

To encode a diagnostic, place the original 1.19 TBC anywhere under `Reference/` using its original filename. Run `python Homebrew/build_ram_probe.py --image Homebrew/display-input.bin`. The encoder writes `Homebrew/display-input.tbc` (about 495 MB). Decode that file with the recovery command above, choosing a fresh output filename, and compare the recovered binary with the input. The generated field stream has been checked by decoding it back to bytes. Playback on physical hardware and compatibility across models remain unverified.

## Hardware questions

The PCU-1/ProED peripheral circuitry, the VCU-1 boot ROM, and any expansion-ROM entry mechanism remain open. Persistent onboard program and graphics storage is a design goal. The existing disassembly and diagnostics target the EM-1.

[Original VCF discussion](https://forum.vcfed.org/index.php?threads/an-x86-computer-that-boots-from-vhs-tape-videonics-directed-plus.1256589/)
