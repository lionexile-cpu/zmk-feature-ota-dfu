/*
 * Copyright (c) 2026 bakajaan
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

/*
 * NRF_POWER->GPREGRET magic values understood by the Adafruit nRF52
 * bootloader (src/main.c, DFU_MAGIC_*). Values have been stable since at
 * least bootloader 0.6.1 (the version Seeed ships on the XIAO nRF52840).
 */
#define ADAFRUIT_DFU_MAGIC_OTA 0xA8         /* DFU_MAGIC_OTA_RESET: BLE OTA DFU */
#define ADAFRUIT_DFU_MAGIC_SERIAL_ONLY 0x4E /* DFU_MAGIC_SERIAL_ONLY_RESET: USB CDC only */
#define ADAFRUIT_DFU_MAGIC_UF2 0x57         /* DFU_MAGIC_UF2_RESET: USB MSC + CDC */
