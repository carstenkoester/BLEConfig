# BLEConfig

Runtime configuration for ESP32 Arduino projects over Bluetooth Low Energy, with the values
stored persistently in flash.

A device built with BLEConfig can be configured from a phone or laptop without reflashing it,
without a network and without a serial cable: declare the settings your sketch needs, and
BLEConfig publishes each one as a BLE characteristic that any generic BLE app can read and
write. Written values are kept in NVS (the ESP32 `Preferences` store) and survive reboots and
reflashing.

The intended pattern is a short configuration window: the device advertises for a minute or so
after power-up, you connect and change what you need, and then Bluetooth switches off for
normal operation (`setTimeout()`, or the sketch calls `end()`).

BLEConfig is used by [dmx-gadgets](https://github.com/carstenkoester/dmx-gadgets): look there to
see it in complete, buildable applications.

## Example

```cpp
#include <BLEConfig.h>

BLEConfig config;
BLEUIntConfigItem brightness("Brightness", 128, 0, 255);   // name, default, min, max
BLEStringConfigItem label("Label", "Unnamed", 20);         // name, default, max length

void setup() {
  Serial.begin(115200);
  config.begin("MyDevice");     // advertises as "MyDevice-xxxxxx" (last 3 bytes of the MAC)
  config.addItem(brightness);
  config.addItem(label);
  config.setTimeout(60);        // close the configuration window after one minute
  config.advertise();
}

void loop() {
  config.loop();
  // use brightness.value() and label.value() ...
}
```

More in [`examples/`](examples/).

## Features

- **Item types**
  - `BLEUIntConfigItem`: unsigned 32-bit integer with a default and an optional valid range
    (`min`, `max`). Writes outside the range are rejected; a stored value outside the range is
    replaced by the default at startup.
  - `BLEIntConfigItem`: signed 32-bit integer, like the unsigned one (default, optional range).
    A client may write 1 to 4 bytes; the value is sign-extended from the width written (a single
    byte 0xFF is -1).
  - `BLEBoolConfigItem`: boolean, one byte 0 or 1; other values are rejected.
  - `BLEStringConfigItem`: UTF-8 string with a default and a maximum length. Longer writes are
    rejected.
- **Write-only items**: `item.setWriteOnly()` (before `addItem()`) for values that should be
  settable but not readable, such as a passphrase: the characteristic has no read property.
- **Persistence**: values are stored in the NVS namespace `BLEConfig`, one key per item. The key
  is the item name; names longer than 15 characters (the NVS limit) are stored under a short
  key derived from the name, so long names work too.
- **Self-describing**: each characteristic carries a User Description descriptor (0x2901) with the
  item name, and a Presentation Format descriptor (0x2904) with its type, so generic BLE apps
  show readable names and values.
- **Unique device names**: `begin(name)` appends the last three bytes of the Bluetooth MAC
  (`name-a1b2c3`) so several identical devices can be told apart. `begin(name, false)` uses the
  name as given.
- **Configuration window**: `begin()` / `advertise()` start it, `end()` stops Bluetooth completely
  (frees the radio for WiFi or ESP-NOW). `setTimeout(seconds, onClose)` closes it by itself that
  long after `begin()`, but not while a client is connected (then when the last one
  disconnects), and calls `onClose` if given; `loop()` must be called for that. Without a
  timeout, `active()` and `connected()` report the state and the sketch decides when to call
  `end()`.
- **Advertising interval**: `setAdvertisingInterval(minMs, maxMs)`, default 500-1000 ms. A long
  interval leaves most of the radio's airtime to WiFi or ESP-NOW during the window: on an ESP32
  receiving ESP-NOW broadcasts, 500-1000 ms removed the packet loss that advertising at 20-40 ms
  added. A scanner sees the device about once a second; `setAdvertisingInterval(20, 40)` makes
  it quicker to discover (about 12 times a second).

## How it looks to a BLE client

| | |
|---|---|
| Service UUID | `84fdef37-0000-41e6-adbd-f87ced6f2e5b` |
| Characteristic UUIDs | `84fdef37-NNNN-41e6-adbd-f87ced6f2e5b`, NNNN = 0001, 0002, ... in the order the items were constructed |
| Properties | read, write (write-only items: write) |
| Unsigned integer | 4 bytes, little endian (format uint32). Writes of 1 to 4 bytes are accepted (little endian) |
| Signed integer | 4 bytes, little endian (format sint32). Writes of 1 to 4 bytes are accepted and sign-extended |
| Boolean | 1 byte, 0 or 1 (format boolean) |
| String | UTF-8 (format utf8) |

Tested with nRF Connect and LightBlue (phones) and with Python/[bleak](https://github.com/hbldh/bleak)
on Linux.

## Limitations

- **No pairing or authentication.** Anyone in range can read and change every item while the
  configuration window is open (write-only items: change, not read). Keep the window short.
- Characteristic UUIDs follow the order in which item objects are constructed. Items defined as
  globals in different source files have no guaranteed order, so their UUIDs can differ between
  builds; clients should find items by their description (0x2901), not by UUID.

## Installation

- **Arduino IDE**: copy or clone this repository into your `libraries` folder (Library Manager
  support is planned) and install NimBLE-Arduino from the Library Manager. Needs the ESP32
  Arduino core 3.x or 4.x.
- **PlatformIO**: `lib_deps = https://github.com/carstenkoester/BLEConfig.git` (pulls in
  NimBLE-Arduino; `platform` must provide the Arduino ESP32 core 3.x or 4.x, for example
  [pioarduino](https://github.com/pioarduino/platform-espressif32)).

Uses [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) (2.x; Arduino Library Manager:
"NimBLE-Arduino") for Bluetooth, which needs about half the flash and much less RAM than the
core's Bluedroid-based `BLE` library, and the core's `Preferences` library.

The value decoding, range checks, NVS keys and device names are plain C++ (`BLEConfig*.h`) with
native unit tests in `test/` (run `pio test -e native` in this repository).

## License

The library is licensed under the [Mozilla Public License 2.0](LICENSE) (MPL-2.0): use it in
any project, open source or not. If you distribute changed versions of the library's own files,
those files stay under the MPL.

The examples in [`examples/`](examples/) are licensed under [0BSD](examples/LICENSE): copy them
into your own sketches and change them freely, without any conditions.
