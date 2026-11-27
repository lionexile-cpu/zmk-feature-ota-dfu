# zmk-feature-ota-dfu

ZMK behaviors that reboot the half where the key was pressed into one of the
DFU modes of the [Adafruit nRF52 bootloader](https://github.com/adafruit/Adafruit_nRF52_Bootloader)
(the bootloader shipped on the Seeed XIAO nRF52840, nice!nano, etc.).

USB マスストレージ (UF2 ドラッグ&ドロップ) が使えない PC でもファームウェアを
更新できるようにするためのモジュールです。

| Behavior   | Node name | GPREGRET | Bootloader mode                                                   |
| ---------- | --------- | -------- | ----------------------------------------------------------------- |
| `&ota_dfu` | `otadfu`  | `0xA8`   | BLE OTA DFU (legacy Nordic SDK11 DFU service, advertises `AdaDFU`) |
| `&ser_dfu` | `serdfu`  | `0x4E`   | USB CDC serial DFU only (no mass storage)                          |

Both use `BEHAVIOR_LOCALITY_EVENT_SOURCE` (same as `&bootloader`), so a key on
the peripheral half reboots the peripheral half. Display names are
`OTA Update Mode` / `Serial Update Mode`, so they can be bound from ZMK Studio /
DYA Studio at runtime.

## Usage

`config/west.yml`:

```yaml
  remotes:
    - name: bakajaan
      url-base: https://github.com/lionexile-cpu
  projects:
    - name: zmk-feature-ota-dfu
      remote: bakajaan
      revision: <sha>
```

Include the behaviors in your shield `.dtsi` or keymap (both halves must see it):

```c
#include <behaviors/ota_dfu.dtsi>
```

Then bind `&ota_dfu` / `&ser_dfu` to a key, or bind it at runtime from ZMK
Studio / DYA Studio. The nodes are always compiled (not `/omit-if-no-ref/`),
because the peripheral half must have them even though its own build never
references them: the central invokes them on the peripheral by device name.

## How it works

The Adafruit bootloader's `check_dfu_mode()` (`src/main.c`) reads
`NRF_POWER->GPREGRET`:

```c
#define DFU_MAGIC_OTA_APPJUM        BOOTLOADER_DFU_START  // 0xB1
#define DFU_MAGIC_OTA_RESET         0xA8
#define DFU_MAGIC_SERIAL_ONLY_RESET 0x4e
#define DFU_MAGIC_UF2_RESET         0x57
```

These values are identical in 0.6.1 (Seeed's stock XIAO bootloader) and in the
current master. On Zephyr 4.1 based ZMK, `&bootloader` uses Zephyr's retention
boot mode; the board's `zmk,magic-boot-mode` chosen node is a 1-byte retention
area in `gpregret1` (= `NRF_POWER->GPREGRET`). This module writes its own magic
value to that same area with `retention_write()` and calls
`sys_reboot(SYS_REBOOT_WARM)` (Cortex-M reboot does not clear GPREGRET).

## Notes / caveats

- **Chrome blocks the legacy DFU service in Web Bluetooth.**
  `00001530-1212-efde-1523-785feabcd123` is on the
  [Web Bluetooth GATT blocklist](https://github.com/WebBluetoothCG/registries/blob/master/gatt_blocklist.txt),
  so a web page cannot talk to the bootloader in OTA mode. Use a native app
  (nRF Connect / nRF Device Firmware Update / nRF Toolbox "legacy DFU" on a
  phone) with a DFU `.zip` package, or use `&ser_dfu` with a Web Serial
  flasher (e.g. DYA Studio's Firmware update page).
- The bootloader does single-bank updates by default: the old application is
  erased when the transfer starts. If a transfer is interrupted, the
  bootloader keeps running in DFU mode (OTA: it re-advertises after a
  disconnect), so retry right away. If it is reset or loses power with no valid
  application, it boots into USB (UF2 + CDC) DFU mode, or OTA DFU mode on
  bootloaders built with `DEFAULT_TO_OTA_DFU`.
- Older bootloaders (before 0.10.0) are known to be flaky in BLE OTA
  (MTU fixed to 23, flash completion handling bugs fixed in 2026-01). The
  [OTAFIX bootloader](https://blog.meshcore.io/2026/04/06/otafix-bootloader)
  bundles those fixes; installing it is a one-time UF2 update over USB.
- Serial DFU mode returns to the application if USB is not enumerated within
  3 seconds, so plug the half into USB before pressing `&ser_dfu`.

## License

MIT
