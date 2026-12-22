**Diagnostic firmware:** See [DIAGNOSTICS.md](DIAGNOSTICS.md) for the private Docker build and counter descriptions. Copy the source to an unshared location before creating `secrets.yaml`.

# Intro
This project uses Fujitsu's proprietary protocol to control a Fujitsu AC(heat pump) unit, interfacing with Home Assistant through ESPHome. It also supports Zone and Zone Group control.

This project is entirely based on unreality [FujiHeatPump](https://github.com/unreality/FujiHeatPump) project.
Huge thanks to [unreality](https://github.com/unreality/) and [jaroslawprzybylowicz](https://github.com/jaroslawprzybylowicz/fuji-iot)!

# How to use:
## Hardware:

See [FujiHeatPump](https://github.com/unreality/FujiHeatPump)'s readme file, I use that exact circuit with a ESP32 development board.
IMPORTANT: I connected the MCP2025 TX RX to the ESP32's Serial 2 line, I used the Serial 1 line for debugging.

## ESPHome:

See fujitsu.yaml for a sample config file. Update as needed for your configuration
Then run on your esphome device (tested with esphome version 2024.12.4):
```bash
$ esphome compile fujitsu.yaml
```

## Zone Support:

Zones and Zone Groups are registered as switches in Home Assistant. Simply remove any Zones/Zone Groups from the sample fujitsu.yaml you do not use. Modification of what Zones are in what Zone Groups is currently not supported - the current Zones in a group are whatever the controller reports.

Zone and Zone Group information is sent together periodically - until this information is received current zone status will not be populated correctly (all zones will report off) and zone groups will be empty. Modification of zone state (either through toggling of individual zones or zone groups) will be cached and actioned once zone information is received from the controller.


Only use as a secondary controller (which is what is this default) has been implemented, and use a primary controller won't work at all.

## Default behaviour:

* The MCP2025 is connected to Serial 2
* The controller is registered as secondary controller, see `void FujitsuClimate::setup()` in `FujitsuClimate.cpp`
* My AC works on 1 degree C step, 16-30 degree temperature range etc...
see `void climate::ClimateTraits FujitsuClimate::traits()` in `FujitsuClimate.cpp` for more details,
modify the function to suit your unit.

## Known issues:
* Sometimes a command is sent but somehow it fails to control the unit, I would have to resend the command from Home Assistant

## Planned work:
* Make traits configurable through the yaml config file
* Get this project merged into the main ESPHome repository

## How to contirbute:
* Use github issues to start a discussion
* Create pull requests
