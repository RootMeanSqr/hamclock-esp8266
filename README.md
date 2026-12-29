# HamClock v3 for ESP8266

This branch keeps the original ESP8266 hardware version of [HamClock](https://clearskyinstitute.com/ham/HamClock) working. It is based on v3.10. The 4.x code on `main` is a mirror of later releases and is not meant for the ESP8266.

The original data server, `clearskyinstitute.com`, no longer provides data. This version gets it from `ohb.hamclock.app` instead.

See the [changelog](CHANGELOG.md) for what has changed since v3.10.

## Known issue

* The POTA and SOTA panes show old activity. The server no longer updates the files v3.10 reads.

## Updating over the network

From v3.11 on, the clock can update itself. It offers a new version when it starts. While it is running, the version number turns red when there is a new one. Tap it to update. Settings are kept.

**v3.10.1 and earlier can not do this.** Install v3.11 or later over USB once, as described below. Later versions can then be installed over the network.

Do not turn the clock off during an update. If the clock no longer starts after one, install a working version over USB.

## Flashing the firmware

These steps are for a HamClock built with the [Adafruit Feather HUZZAH ESP8266](https://www.adafruit.com/products/2821), which has 4 MB of flash. They have been tested when upgrading from v3.10, which keeps all settings. If your clock runs an older version, write down your settings first.

### 1. Get ready

You need:

* The firmware file, `ESPHamClock.ino.bin`. Download it from the [Releases page](https://github.com/RootMeanSqr/hamclock-esp8266/releases) if one is posted there, or [build it](#building-the-firmware).
* A USB **data** cable. Charge-only cables do not work.
* Python 3 and esptool:

  ```
  python3 -m pip install esptool
  ```

  If your system refuses to install it that way, use `pipx install esptool`.

### 2. Connect the clock

Unplug the clock's own power supply, then connect the clock to your computer. Find its serial port:

| System | Typical port | How to find it |
|---|---|---|
| Linux | `/dev/ttyUSB0` | `ls /dev/ttyUSB*` |
| macOS | `/dev/cu.usbserial-XXXX` | `ls /dev/cu.*` |
| Windows | `COM3` | Device Manager, under Ports |

Use your own port in place of `/dev/ttyUSB0` below. Check that esptool can reach the clock:

```
esptool --chip esp8266 --port /dev/ttyUSB0 flash-id
```

It should report a flash size of 4MB. The clock restarts each time you run esptool. This is normal.

### 3. Back up the clock

This saves everything on the clock, so you can put it back exactly as it was. It takes about two minutes.

```
esptool --chip esp8266 --port /dev/ttyUSB0 --baud 460800 read-flash 0 0x400000 hamclock-backup.bin
```

**Keep this file private. It contains your WiFi password.**

### 4. Write the firmware

```
esptool --chip esp8266 --port /dev/ttyUSB0 --baud 460800 write-flash 0x0 ESPHamClock.ino.bin
```

This takes less than a minute. Do not unplug the clock until you see `Hash of data verified`.

Only the program is replaced. Settings and saved maps are stored elsewhere in flash and are kept. Do not use `erase-flash`, which deletes them.

### 5. Check the clock

The clock restarts by itself. Startup takes about a minute, or longer if it downloads new maps. The version is shown below the call sign, and at `http://<clock address>/get_sys.txt`, which should also list `ohb.hamclock.app` as `BEHost`.

### Restoring the backup

```
esptool --chip esp8266 --port /dev/ttyUSB0 --baud 460800 write-flash 0x0 hamclock-backup.bin
```

### Troubleshooting

* **No serial port appears:** try another USB cable, then another USB port. Windows and macOS may need the [Silicon Labs CP210x driver](https://www.silabs.com/developer-tools/usb-to-uart-bridge-vcp-drivers).
* **Permission denied on Linux:** run `sudo usermod -aG dialout $USER`, then log out and back in.
* **Port is busy:** close any serial monitor or other program using it.
* **Transfer fails or stalls:** run the command again with `--baud 115200`.

The clock prints its WiFi password to the serial port when it starts. Remove it before sharing a serial log.

## Building the firmware

Install [arduino-cli](https://arduino.github.io/arduino-cli/latest/installation/), then install the ESP8266 core and libraries. These are the versions used for releases:

```
URL=https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core update-index --additional-urls $URL
arduino-cli core install esp8266:esp8266@2.7.4 --additional-urls $URL
arduino-cli lib install --no-deps \
    "Adafruit GFX Library@1.11.9" \
    "Adafruit BusIO@1.16.0" \
    "Adafruit Unified Sensor@1.1.14" \
    "Adafruit RA8875@1.4.2" \
    "Adafruit BME280 Library@2.2.4" \
    "Adafruit MCP23017 Arduino Library@2.3.2" \
    "Adafruit LTR329 and LTR303@2.0.1" \
    "Time@1.6.1"
```

Build from the top of this repository:

```
arduino-cli compile -b esp8266:esp8266:huzzah:xtal=160,eesz=4M2M --output-dir build ESPHamClock
```

The firmware is `build/ESPHamClock.ino.bin`. Keep the `eesz=4M2M` option. It sets the flash layout, and a different layout would lose the clock's settings and maps.

Want to change HamClock? See [CONTRIBUTING.md](CONTRIBUTING.md).

## Credits

HamClock was written by Elwood Downey, WB0OEW. This repository is a fork of [fang64/hamclock](https://github.com/fang64/hamclock), a mirror of the HamClock source code.
