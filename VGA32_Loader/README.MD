# DirectED SD loader for the TTGO VGA32 V1.4

The ESP32 plays DirectED boot programs from a FAT32 microSD card. It generates monochrome interlaced NTSC on the red channel using the board's stock resistor network. Connect DE-15 pin 1 (red) to the RCA center and pin 6 (red return) to the RCA shell. Connect the RCA cable to the video input normally fed by the MAIN playback VCR. Only the DirectED input should terminate this signal in 75 ohms. Use high impedance if probing that terminated connection.

## Flash and run

The merged image in `firmware/` includes the bootloader and partition table for a classic ESP32 with 4 MB flash. Flashing replaces the existing board software. For example, substitute your board's serial port:

```sh
python -m esptool --chip esp32 --port COM5 write-flash 0x0 firmware/VGA32-DirectED.bin
```

1. Copy a block-aligned DirectED executable to the card root as `boot.bin`. The recovered DirectED 1.19 image is one candidate. The package's SD folder also includes the display/input and RAM-write diagnostics. The latter provides a bus marker and has no on-screen interface.
2. Power the DirectED to its startup-tape prompt, insert the card in the VGA32, and reset the VGA32. Its 674-field leader takes about 11.2 seconds. The 413-block 1.19 image takes another 13.8 seconds per pass at nominal speed. The program blocks repeat while the board is powered.
3. Press the VGA32 user button (GPIO36) to cycle through root-level `.bin` files in filename order. Each selection restarts the leader. With no `boot.bin`, startup selects the first filename in that order. A USB serial terminal at 115200 baud accepts `list`, `play filename.bin`, `next`, `stop`, and `rescan`. Send a newline after each command. Use `rescan` after changing cards.

## Program format and output

Images preserve the 256-byte loader prefix and consist of 2–1024 complete 512-byte blocks. These limits reflect the nonzero final index and 10-bit block index handled by the EM-1 loader. The firmware emits the allocation descriptor recovered from the 1.19 tape. Other tape families can require different descriptors. Conventional videos, raw EPROM dumps and graphics-library asset tapes are different input formats.

The V1.4 SD interface uses SCK 14, MISO 2, MOSI 12 and CS 13. GPIO21 drives the lower-weight red resistor and GPIO22 the higher-weight resistor. I2S1 LCD mode and a circular DMA descriptor chain generate 224 output samples per line and 525 lines per frame. The two fields have separate headers and share a program block. The encoder produces the 1.19 leader header sequence on a blank background and sends blocks 1 through the final index, then block 0. Slow SD reads let DMA repeat a complete frame until the next frame is ready.

The firmware requests sync, blanking and white with GPIO22:GPIO21 values 00, 01 and 11. The expected line period is 63.56 µs. On a board fitted with 400 Ω and 800 Ω red resistors, ideal loaded levels are 0, 0.24 and 0.72 V, respectively. Actual levels and DirectED receiver tolerance require measurement.

## Build from source

Open `VGA32.ino` with Arduino-ESP32 3.3.12, select **ESP32 Dev Module**, 4 MB flash, DIO, 40 MHz flash clock and the default partition scheme. The firmware uses the core's SD, SPI and FS libraries. The included PlatformIO configuration targets the same Arduino core. The I2S register implementation is specific to the original ESP32.
