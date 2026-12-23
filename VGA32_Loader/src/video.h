#pragma once
#include <stdint.h>

bool videoInit();
void videoStop();
void videoPrepare(unsigned bank, uint32_t field, unsigned blocks, const uint8_t *payload);
void videoStart();
bool videoPlaying(unsigned bank);
void videoQueue(unsigned from, unsigned to);
