#include "video.h"
#include "tape.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_private/periph_ctrl.h>
#include <esp_rom_gpio.h>
#include <soc/gpio_sig_map.h>
#include <soc/i2s_struct.h>
#include <soc/lldesc.h>

namespace {
using namespace tape;
struct Bank {
    lldesc_t chain[lines];
    uint8_t heads[2][3][samples];
    uint8_t body[dataRows][samples];
};
Bank *banks[2];
alignas(4) uint8_t templates[12][samples];
unsigned templateCount;
bool running;

uint8_t *timingLine(unsigned row) {
    uint8_t temp[samples];
    baseLine(temp, row);
    for (unsigned i = 0; i < templateCount; ++i)
        if (memcmp(temp, templates[i], samples) == 0) return templates[i];
    if (templateCount == 12) return nullptr;
    memcpy(templates[templateCount], temp, samples);
    return templates[templateCount++];
}
}

bool videoInit() {
    for (auto &bank : banks) {
        bank = static_cast<Bank *>(heap_caps_calloc(1, sizeof(Bank), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
        if (!bank) return false;
        for (unsigned row = 0; row < lines; ++row) {
            unsigned parity = row >= 262;
            unsigned y = row - parity * 262;
            auto &d = bank->chain[row];
            d.owner = 1;
            d.eof = (row == 0);
            d.size = d.length = samples;
            if (y >= headerRow && y < headerRow + 3)
                d.buf = bank->heads[parity][y - headerRow];
            else if (y >= dataRow && y < dataRow + dataRows)
                d.buf = bank->body[y - dataRow];
            else d.buf = timingLine(row);
            if (!d.buf) return false;
            d.qe.stqe_next = &bank->chain[(row + 1) % lines];
        }
    }
    periph_module_enable(PERIPH_I2S1_MODULE);
    pinMode(21, OUTPUT);
    pinMode(22, OUTPUT);
    esp_rom_gpio_connect_out_signal(21, I2S1O_DATA_OUT0_IDX, false, false);
    esp_rom_gpio_connect_out_signal(22, I2S1O_DATA_OUT0_IDX + 1, false, false);
    return true;
}

void videoStop() {
    if (!running) return;
    I2S1.conf.tx_start = 0;
    I2S1.out_link.stop = 1;
    periph_module_reset(PERIPH_I2S1_MODULE);
    running = false;
}

void videoPrepare(unsigned index, uint32_t field, unsigned blocks, const uint8_t *payload) {
    Bank &bank = *banks[index];
    uint8_t bytes[516] = {};
    if (payload) {
        memcpy(bytes, payload, 512);
        finish(bytes, 512);
    }
    for (unsigned row = 0; row < dataRows; ++row)
        dataLine(bank.body[row], bytes + row * 3);
    for (unsigned parity = 0; parity < 2; ++parity) {
        header(bytes, field + parity, blocks);
        for (unsigned row = 0; row < 3; ++row)
            dataLine(bank.heads[parity][row], bytes + row * 3);
    }
    bank.chain[lines - 1].qe.stqe_next = bank.chain;
}

void videoStart() {
    periph_module_reset(PERIPH_I2S1_MODULE);
    I2S1.conf2.val = 0;
    I2S1.conf2.lcd_en = 1;
    I2S1.conf2.lcd_tx_wrx2_en = 1;
    I2S1.sample_rate_conf.val = 0;
    I2S1.sample_rate_conf.tx_bits_mod = 8;
    I2S1.sample_rate_conf.tx_bck_div_num = 1;
    // PLL_D2 (160 MHz) / (45 + 25/63) = 224 * 525 * 30000/1001 Hz.
    I2S1.clkm_conf.val = 0;
    I2S1.clkm_conf.clk_en = 1;
    I2S1.clkm_conf.clkm_div_num = 45;
    I2S1.clkm_conf.clkm_div_a = 63;
    I2S1.clkm_conf.clkm_div_b = 25;
    I2S1.fifo_conf.val = 0;
    I2S1.fifo_conf.tx_fifo_mod_force_en = 1;
    I2S1.fifo_conf.tx_fifo_mod = 1;
    I2S1.fifo_conf.tx_data_num = 32;
    I2S1.fifo_conf.dscr_en = 1;
    I2S1.conf1.val = 0;
    I2S1.conf1.tx_pcm_bypass = 1;
    I2S1.conf_chan.val = 0;
    I2S1.conf_chan.tx_chan_mod = 1;
    I2S1.conf.val = 0;
    I2S1.conf.tx_right_first = 1;
    I2S1.timing.val = 0;
    I2S1.lc_conf.val = 0;
    I2S1.lc_conf.out_data_burst_en = 1;
    I2S1.lc_conf.outdscr_burst_en = 1;
    __sync_synchronize();
    I2S1.out_link.addr = uintptr_t(banks[0]->chain);
    I2S1.out_link.start = 1;
    I2S1.conf.tx_start = 1;
    running = true;
}

bool videoPlaying(unsigned index) {
    return I2S1.out_eof_des_addr == uintptr_t(banks[index]->chain);
}

void videoQueue(unsigned from, unsigned to) {
    // Publish only a complete frame. Slow card reads repeat the previous
    // frame with continuous sync. Row-zero EOF confirms the handover.
    __sync_synchronize();
    banks[from]->chain[lines - 1].qe.stqe_next = banks[to]->chain;
    __sync_synchronize();
}
