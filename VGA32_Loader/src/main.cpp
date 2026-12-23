#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include "tape.h"
#include "video.h"

namespace {
SPIClass cardBus(HSPI);
File program;
String current, command;
unsigned blocks, pendingBank;
uint32_t field;
bool mounted, ready;
uint32_t lastSwitch;

bool mountCard() {
    if (!mounted) mounted = SD.begin(13, cardBus, 8000000);
    if (!mounted) Serial.println("SD mount failed. Insert a FAT32 card, then enter rescan.");
    return mounted;
}

String browse(const String &after, bool list) {
    File root = SD.open("/");
    String first, next;
    for (File f = root.openNextFile(); f; f = root.openNextFile()) {
        String path = f.path(), lower = path;
        lower.toLowerCase();
        if (f.isDirectory() || !lower.endsWith(".bin")) continue;
        if (list) Serial.printf("%s  %u bytes\n", path.c_str(), unsigned(f.size()));
        if (!first.length() || path < first) first = path;
        if (path > after && (!next.length() || path < next)) next = path;
    }
    return next.length() ? next : first;
}

void stop() {
    videoStop();
    program.close();
    current = "";
}

void play(String path) {
    if (!ready || !mountCard()) return;
    if (!path.startsWith("/")) path = "/" + path;
    File f = SD.open(path, FILE_READ);
    size_t size = f ? f.size() : 0;
    if (!f || f.isDirectory() || size < 1024 || size > 1024 * 512 || size % 512) {
        Serial.println("Expected a readable, block-aligned boot image of 2 through 1024 blocks.");
        return;
    }
    stop();
    program = f;
    current = path;
    blocks = size / 512;
    field = 2;
    pendingBank = 0;
    videoPrepare(0, 0, blocks, nullptr);
    videoStart();
    lastSwitch = millis();
    Serial.printf("Playing %s (%u blocks), starting with the 1.19 leader.\n", path.c_str(), blocks);
}

void autoPlay() {
    if (!mountCard()) return;
    String path = SD.exists("/boot.bin") ? String("/boot.bin") : browse("", false);
    if (path.length()) play(path);
    else Serial.println("No .bin files in card root.");
}

void serviceVideo() {
    if (!program) return;
    if (!videoPlaying(pendingBank)) {
        if (millis() - lastSwitch > 1000) {
            stop();
            Serial.println("Video DMA stalled. Playback stopped.");
        }
        return;
    }
    uint8_t payload[512];
    if (field >= tape::leadFields) {
        unsigned block = tape::blockFor(field, blocks);
        if (!program.seek(block * 512) || program.read(payload, sizeof(payload)) != sizeof(payload)) {
            stop();
            SD.end();
            mounted = false;
            Serial.println("SD read failed. Playback stopped. Use rescan after checking the card.");
            return;
        }
    }
    unsigned next = 1 - pendingBank;
    videoPrepare(next, field, blocks, field >= tape::leadFields ? payload : nullptr);
    videoQueue(pendingBank, next);
    pendingBank = next;
    field += 2;
    lastSwitch = millis();
}

void execute(String line) {
    line.trim();
    if (line == "list") { if (mountCard()) browse("", true); }
    else if (line.startsWith("play ")) play(line.substring(5));
    else if (line == "next") { if (mountCard()) play(browse(current, false)); }
    else if (line == "stop") stop();
    else if (line == "rescan") { stop(); SD.end(); mounted = false; autoPlay(); }
    else Serial.println("list | play filename.bin | next | stop | rescan");
}
}

void setup() {
    Serial.begin(115200);
    pinMode(36, INPUT);  // VGA32 user button, external board pull-up
    ready = videoInit();
    if (!ready) { Serial.println("Insufficient internal DMA memory."); return; }
    cardBus.begin(14, 2, 12, 13);
    autoPlay();
}

void loop() {
    serviceVideo();
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\r' || c == '\n') {
            if (command.length()) execute(command);
            command = "";
        } else if (command.length() < 300) command += c;
    }
    static bool raw = true, stable = true;
    static uint32_t changed;
    bool level = digitalRead(36);
    if (raw != level) { raw = level; changed = millis(); }
    if (raw != stable && millis() - changed >= 40) {
        stable = raw;
        if (!stable) execute("next");
    }
    delay(1);
}
