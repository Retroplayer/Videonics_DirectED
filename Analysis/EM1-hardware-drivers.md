# EM-1 NTSC hardware and ROM driver notes

Scope: static analysis of the 8 KiB IRMR0010-01 EPROM. Addresses in this note are hexadecimal ROM file offsets unless a segment or port is specified. The recovered DirectED 1.19 application provides a second source for calling conventions. Hardware confirmation is pending for both models.

## CPU peripheral map

Startup writes 07 to FFFE (OPCN), 0F to FFFD (OPSEL), and 00 to FFFC (OPHA). The following writes select the low address byte of each on-chip peripheral. NEC's uPD70208 data book, internal-register table and figures 12–13, identifies the registers. These blocks are part of the V40.

| Peripheral | Relocation write | Examples in EM-1 |
|---|---|---|
| Interrupt controller | FFFA = 20 | 0053–005D initializes 20/21. Port 21 is the interrupt mask. 0393 acknowledges at 20. |
| Timer | FFF9 = 40 | 0047–0051 programs 43/41. 0F9E latches counter 2 via 43 and reads 42 twice. |
| Serial controller | FFF8 = 60 | 005F–0069 programs 62,61,63. 0E25 polls 61 and transfers a byte through 60. External routing and electrical standard are unknown. |
| DMA | FFFB = 80 | 0717–0733 selects and programs the transfer, including count minus one at 82/83 and the address at 84–86. |

Source: https://bitsavers.trailing-edge.com/components/nec/_dataBooks/1991_16_bit_V-Series_Microprocessor_Data_Book.pdf#page=162

## Display

021D installs the first 48 vectors from table 026D. INT 10h points to 113A. AH selects one of 25 word entries at 1108. Several nominal PC BIOS services, including AH=0Eh, map directly to RET at 1170. The DOS-style dollar-terminated print wrapper at 1056 also calls that stub.

ROM data segment 0040h contains the draw selector at offset 0040h and the display selector at 0041h. BF6 and C08 compute descriptor offsets as 0080h + selector * 20h. AH=12h copies state from the displayed descriptor to the other descriptor and selects it for drawing. AH=16h takes AL as display selector. In the 17D5 handler some changes depend on ROM state and the interrupt path. The display-input example uses the already selected display descriptor without flipping pages.

| Descriptor offset | ROM evidence |
|---|---|
| +02h | Segment used for video control data. AH=13h builds entries in it at 162C. |
| +0Ch | Bitmap segment. AH=14h fills 2D30h bytes starting at segment offset zero with AL at 1652. |
| +10h,+12h | Font segment and offset, respectively. 11B6 dereferences these; 1537 selects the defaults or takes CX:DX. |
| +14h,+16h | Horizontal and vertical cell advances used by 11D3. |
| +1Ah,+1Ch | Y and X cursor positions respectively. 1231 writes both. |

1588 maps X in CX and Y in DX to ES:DI at byte offset 48 decimal × Y + floor(X/8), returning X modulo 8 in BL. The cleared span holds 241 rows of 48 bytes, or 384 bit positions per row. That describes the working plane. Output cropping, pixel order within a byte, analog levels and palette or overlay routing need bench checks. AH=09h and 0Ah share a glyph renderer at 12D3. Font availability matters: the boot-default font structure at 1961 has first and last character code both zero. A general ASCII font therefore cannot be assumed at handoff.

## Input

INT 16h enters 109E. AH=01h compares the read and write indices and returns through RETF 2, so the caller gets the comparison's ZF. ZF set means empty. Otherwise AL is the next byte without removal. AH=00h waits for and consumes one byte, returning it in AL. AH=03h resets both indices to 3 and discards the queue. Ring base is 0040:0030. The event producer at 10F1 is called from 05FD. Keep the ROM interrupt machinery running.

The 1.19 application uses AH=01h at file offset 085Eh and branches on ZF, then invokes AH=00h at 087Ah. Its display wrapper at 0239h issues INT 10h with AX=0600h, then AH=02h. This corroborates selected service conventions. Individual remote codes, repeats and releases are unverified. The separate PCU-1 XT keyboard interface has no established address from this EM-1 analysis.

## External I/O evidence

The 039B interrupt path combines a timer reading with port 78h bit 7, queues the result in segment 0020h, and writes 79h. This is a timing-sensitive input path; its relationship to individual remote buttons is open. At 09DC the ROM serializes RAM bytes using bit 7 of FBh as data, strobes bit 6, and sets bit 5 after the sequence. The physical target has not been identified. No ASIC pinout or 6845 compatibility is assumed.

## Bench diagnostic and reproduction

Homebrew/display-input.s draws two bars in the current display bitmap. Between the bars it renders the latest queued byte in eight cells, most significant bit first from left to right. A set bit writes FF into the corresponding cell. The idle stage and a button press test different paths. If the bars appear but never change, record the read and write indices around a remote press before assigning button codes. If neither bar appears, verify execution independently before attributing the failure to input.

Assemble from Homebrew with GNU as --32 -o display-input.o display-input.s, then objcopy -O binary -j .text display-input.o display-input.bin. Run build_ram_probe.py --image display-input.bin with NumPy and the archived TBC present. The two-block capture was decoded back to the assembled program and compared byte for byte. Physical display, input and boot remain untested.
