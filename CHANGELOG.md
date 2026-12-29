# Changelog

Changes to the ESP8266 version of HamClock since the original v3.10. Newest first.

## Unreleased

### Fixed

* Turn the display on and off at the set times even when the light sensor has changed its brightness, or the clock was busy at that minute. Before, the display could stay off in the morning until tapped.

## v3.12

### Added

* Add a WWFF pane, which works like the POTA and SOTA panes.
* Add an Other_OTA pane, which combines four programs. A letter marks each spot: M for GMA (mountains), L for LLOTA, T for TOWERS, and B for WWBOTA (bunkers).

### Fixed

* Show current activity in the POTA and SOTA panes, instead of old spots from May 2026.

## v3.11

### Added

* Update over the network. The clock offers new versions when it starts, or when you tap the version number.
* Check that each update is signed by this project before installing it.

### Changed

* Get updates from `hamclock.sixrf.dev`. Weather and other data still come from `ohb.hamclock.app`.

## v3.10.1

### Changed

* Get all data from `ohb.hamclock.app`, because `clearskyinstitute.com` no longer provides it.
* Never offer to update over the network. Install new versions over USB, as described in the [README](README.md#flashing-the-firmware).
* Show the version on screen as `v3.10.1`, so it does not run into the IP address.

### Fixed

* Show humidity alone when the weather report has no pressure, instead of a false reading.
* Find the photocell after startup if it was too dark to detect when the clock started. Before, the display stayed at full brightness until the next restart.
