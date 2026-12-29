# Changelog

Changes to the ESP8266 version of HamClock since the original v3.10. Newest first.

## v3.10.1

### Changed

* Get all data from `ohb.hamclock.app`, because `clearskyinstitute.com` no longer provides it.
* Never offer to update over the network. Install new versions over USB, as described in the [README](README.md#flashing-the-firmware).
* Show the version on screen as `v3.10.1`, so it does not run into the IP address.

### Fixed

* Show humidity alone when the weather report has no pressure, instead of a false reading.
* Find the photocell after startup if it was too dark to detect when the clock started. Before, the display stayed at full brightness until the next restart.
