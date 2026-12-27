# DirectED tools for Windows

## Back up a program tape

Run **DirectED-Tape-Backup.exe** on Windows x64. It saves one `.bin` containing the original 512-byte blocks in order, including block zero and its program prefix.

1. Connect the playback VCR's composite output to the VCU's MAIN playback input. Use the same internal USB UART and RTS trigger as the serial loader. The receiver targets the VCU-1 NTSC 3.02 ROM.
2. Cue the tape before the program and pause. Reset the VCU to its startup-tape prompt.
3. Select the COM port, click **Back up tape…**, and choose a `.bin` filename. The tool loads its receiver into VCU RAM over serial.
4. When **Ready. Press Play on the VCR.** appears, play the tape. The tool saves automatically after receiving the final-block marker and every block from zero through that index. If progress stalls, replay the same program with the tool still running. It retains the good blocks in memory.

Cancel discards an incomplete backup. Conflicting copies stop the backup and leave any existing destination file intact. Reset the VCU to its startup prompt before starting another backup. This tool requires a program tape with its VBI headers intact.

For a catalog entry, use **Copy result** after saving. The result includes the BIN's SHA-256, byte and block counts, and the seven descriptor bytes if observed consistently with a complete mask and valid XOR. Add the title, version, catalog number and tested hardware from the physical tape and bench notes. A recipient can check a download with `Get-FileHash program.bin -Algorithm SHA256`.

To verify a replacement cassette, reset the VCU, click **Verify recording**, select the reference tape BIN and play the recording when prompted. Exact program match means every indexed payload byte and the final block index matched. The report lists the observed VBI descriptor separately for comparison with the catalog. If the tape ends with gaps, replay it or click **Finish comparison** to see the missing count and differing block indices. Verification reads the reference BIN without writing a file.

The desktop test exercised the receiver against the actual boot ROM in an emulator, supplying tape bytes at the DMA boundary. A real-tape capture is still pending.

## Load a program

Run **DirectED-Serial-Loader.exe** on a Windows x64 PC. The standalone build includes Python, Tk and pySerial.

1. Connect the USB UART adapter to the VCU-1's internal serial connection, with RTS wired to the verified IRQ6 trigger contact. The [wiring and ROM notes](../Homebrew/vcu-serial/README.md) describe the NTSC 3.02 board. The external PCU RS-232 connector has a different electrical interface.
2. Reset the VCU-1 to the startup-tape prompt. Close any terminal using the adapter.
3. Select the adapter's COM port and browse to the program. For the fixed 1.19 editor use `Homebrew/VCU1-119-mainmenu.bin`. For reconstructed graphics Library 1 use `Analysis/GraphicsLibrary1.bin`. Leave **Raw homebrew** unchecked for both.
4. Select **Load and run** and click **Start**. The tool pulses RTS, waits for the ROM announcement and uploads at 125,000 baud, 8N1, in buffered records. When the ROM acknowledges launch, check the VCU display.

Select **Raw homebrew** for a headerless binary assembled to execute at offset 0100h, such as `Homebrew/vcu-serial/monitor.bin`. DirectED tape images already include the 256-byte prefix and load at offset zero. Supply a program built for the target hardware.

## Record a serial program to VHS

In **DirectED Serial Loader**, select the COM port and browse to the raw program. Check **Raw homebrew**, select **Write program tape**, and click **Start**. Connect **Main VCR Out** to the deck's composite line input. Once the writer launches, record several complete passes. The VCU repeats the program until reset.

The writer adds a 256-byte prefix, pads the last block (minimum two blocks), and includes allocation descriptor `81h` in the VBI sequence. A receiving VCU-1 then allocates the program at `0080:0000` and enters its first instruction at `0080:0100`. The source file is read only. For a complete supported tape BIN, leave **Raw homebrew** unchecked to keep its existing prefix and payload.

For a shared tape BIN, leave **Tape layout** on **Automatic** when the saved pointers identify the correct layout. If the catalog confirms a different layout or the BIN lacks usable pointers, select **Catalog: 01h** or **Catalog: 81h**. These choices reproduce the known descriptor patterns `01 00 00 00 00 00 01` and `81 00 00 00 00 00 81`, respectively. Other descriptor patterns require further support.

If a transfer fails partway, reset the VCU to the startup-tape prompt before retrying. A timeout waiting for the first byte means the loader received no announcement from the ROM. Check the selected COM port and the RTS trigger connection.

## Load addresses and file offsets

On the VCU-1 NTSC 3.02 ROM, the native tape loader chooses the program segment from the tape allocation descriptor. Descriptor `01h` gives a load base of `08C6:0000` and entry at `08C6:0100`. Descriptor `81h` gives `0080:0000` and `0080:0100`. The serial ROM's `H` command selects segment `0080h` and `G` enters at `0080:0100`.

- **Tape backup:** The helper itself is a raw serial program at `0080:0100`. It receives tape blocks into scratch RAM. In the saved BIN, file offset is always `block index × 512`. Block zero retains its exact on-tape bytes. Neither the scratch address nor the serial load segment belongs in the file.
- **Serial loader:** The loader reads the three saved entry pointers in a tape image. For `08C6:0100`, a small RAM stage checks the ROM and re-enters its allocator with descriptor `01h` before receiving the image. For `0080:0100` it uses the normal serial allocation. Unknown or inconsistent pointers are reported before transfer. The ROM constructs the runtime prefix before launching. The allocation restores the load address; software can still depend on the target model's firmware or peripherals.
- **VGA32 tape playback:** The generated tape headers carry the allocation descriptor. The current player infers it from saved prefix pointers for the known images. A payload-only BIN does not independently preserve the original VBI descriptor.

## Build from source

From the project root with Windows x64 Python and Tk installed:

```powershell
py -m pip install pyserial pyinstaller
py -m PyInstaller --onefile --windowed --exclude-module keystone --name DirectED-Serial-Loader --add-data "Homebrew/vcu-serial/tape_allocation.bin;." --add-data "Homebrew/vcu-serial/program_tape.template;." --distpath Windows Homebrew/vcu-serial/windows_loader.py
py -m PyInstaller --onefile --windowed --name DirectED-Tape-Backup --add-data "Homebrew/vcu-serial/archive_receiver.bin;." --distpath Windows Homebrew/vcu-serial/windows_tape_backup.py
```
