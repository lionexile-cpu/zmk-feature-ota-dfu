/*
 * Copyright (c) 2026 bakajaan
 *
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT zmk_behavior_adafruit_dfu

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/logging/log.h>

#include <drivers/behavior.h>
#include <zmk/behavior.h>

#if DT_HAS_CHOSEN(zmk_magic_boot_mode)
#include <zephyr/retention/retention.h>
#else
#include <hal/nrf_power.h>
#endif

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

/*
 * The Adafruit nRF52 bootloader reads the 8-bit NRF_POWER->GPREGRET register
 * on boot (check_dfu_mode() in src/main.c) and enters:
 *   0xA8 (DFU_MAGIC_OTA_RESET)         -> BLE OTA DFU, SoftDevice started by the bootloader
 *   0x4E (DFU_MAGIC_SERIAL_ONLY_RESET) -> USB CDC serial DFU only (no mass storage)
 *   0x57 (DFU_MAGIC_UF2_RESET)         -> UF2 mass storage + CDC (what &bootloader does)
 *
 * On ZMK boards using Zephyr's retention boot mode (e.g. xiao_ble//zmk), the
 * chosen "zmk,magic-boot-mode" node is a 1-byte retention area that lives in
 * GPREGRET (gpregret1). &bootloader writes 0x57 there through the
 * bootmode-to-magic mapper; we write our own value to the very same register.
 * Zephyr's Cortex-M sys_reboot() does not touch GPREGRET, so the value
 * survives the warm reset.
 */
#if DT_HAS_CHOSEN(zmk_magic_boot_mode)
BUILD_ASSERT(DT_REG_SIZE(DT_CHOSEN(zmk_magic_boot_mode)) == 1,
             "zmk,behavior-adafruit-dfu needs a 1-byte GPREGRET magic area "
             "(Adafruit nRF52 bootloader)");
#endif

struct behavior_adafruit_dfu_config {
    uint8_t magic;
};

static int write_magic(uint8_t magic) {
#if DT_HAS_CHOSEN(zmk_magic_boot_mode)
    const struct device *dev = DEVICE_DT_GET(DT_CHOSEN(zmk_magic_boot_mode));

    if (!device_is_ready(dev)) {
        return -ENODEV;
    }
    return retention_write(dev, 0, &magic, sizeof(magic));
#else
    nrf_power_gpregret_set(NRF_POWER, 0, magic);
    return 0;
#endif
}

static int on_keymap_binding_pressed(struct zmk_behavior_binding *binding,
                                     struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct behavior_adafruit_dfu_config *cfg = dev->config;

    LOG_INF("Rebooting into Adafruit bootloader DFU mode 0x%02x", cfg->magic);

    int ret = write_magic(cfg->magic);
    if (ret < 0) {
        LOG_ERR("Failed to set the bootloader magic value (%d)", ret);
        return ZMK_BEHAVIOR_OPAQUE;
    }

    sys_reboot(SYS_REBOOT_WARM);

    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_adafruit_dfu_driver_api = {
    .binding_pressed = on_keymap_binding_pressed,
    /* Like &bootloader: run on the half where the key was pressed, so a key on
     * the peripheral half reboots the peripheral. */
    .locality = BEHAVIOR_LOCALITY_EVENT_SOURCE,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

#define ADAFRUIT_DFU_INST(n)                                                                       \
    BUILD_ASSERT(DT_INST_PROP(n, magic) > 0 && DT_INST_PROP(n, magic) <= 0xFF,                     \
                 "magic must fit in GPREGRET (1..0xFF)");                                          \
    static const struct behavior_adafruit_dfu_config behavior_adafruit_dfu_config_##n = {          \
        .magic = DT_INST_PROP(n, magic),                                                           \
    };                                                                                             \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, &behavior_adafruit_dfu_config_##n, POST_KERNEL,   \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,                                   \
                            &behavior_adafruit_dfu_driver_api);

DT_INST_FOREACH_STATUS_OKAY(ADAFRUIT_DFU_INST)

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
