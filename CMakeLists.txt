# Copyright (c) 2026 bakajaan
# SPDX-License-Identifier: MIT

if(CONFIG_ZMK_BEHAVIOR_ADAFRUIT_DFU)
  zephyr_include_directories(include)
  target_sources(app PRIVATE src/behavior_adafruit_dfu.c)
endif()
