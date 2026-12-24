# Mia · ESPHome CO₂ monitor

**[Mia R6.9 · Enclosure under development. Build plate glue is required for printing.](enclosure/R6.9/README.en.md)**

![Mia R6.9](enclosure/R6.9/media/01.png)

[Инструкция на русском](README.ru.md)

Mia is an animated poodle who reacts to the CO₂ level in the room. She tilts her head as CO₂ rises, pants when it gets stuffy, and curls up at night. The clock, temperature, humidity and CO₂ reading stay visible in every scene.

This project started as **custom ESPHome firmware for a store-bought GeekMagicClock (GeekMagic Clock)** with an added CO₂ sensor. You can also build it with an ESP8266, a square TFT and a Sensirion sensor.

![Six simulated displays. The top row shows daytime and the bottom row shows nighttime at 824, 1240 and 1680 ppm.](docs/preview.gif)

The preview simulates the firmware renderer. The device draws the animation from flash in six-line strips. It doesn't need GIF files, a full framebuffer or an external font service.

| CO₂ reading | Day | Night |
| --- | --- | --- |
| ≤ 1000 ppm | Green digits, smile and hearts | Asleep on her back |
| > 1000 to 1500 ppm | Yellow digits, slow head tilt, breeze and question marks | Resting on her paws |
| > 1500 ppm | Red digits, panting, wind and exclamation marks | Curled up tightly |

## Hardware and wiring

| Part | Reference setup |
| --- | --- |
| Controller | ESP8266, ESP-12E board profile (`esp12e`), 160 MHz |
| Display | ST7789V, **240 × 240 pixels**, RGB565, SPI mode 3 at 40 MHz |
| Sensor | Sensirion SCD4x (SCD40 or SCD41), I²C, 30 s update interval |
| Integration | ESPHome native API with Home Assistant, Wi-Fi OTA updates |

Check the board, display controller and pinout of your particular GeekMagicClock revision before flashing. The seller's product name alone doesn't establish compatibility.

| Signal | ESP8266 GPIO |
| --- | --- |
| TFT SCLK / MOSI | GPIO14 / GPIO13 |
| TFT DC / RESET | GPIO0 / GPIO2 |
| TFT CS | Permanently selected, no software CS |
| Backlight control | GPIO5, active low PWM |
| SCD4x SDA / SCL | GPIO3 / GPIO1 |

For a DIY build use a common ground, 3.3 V logic and a power supply suitable for your modules. Keep the ESP8266 boot pins at their required levels during reset. GPIO1 and GPIO3 double as serial pins. UART logging is disabled. If a serial adapter and the sensor interfere during initial flashing, disconnect the sensor from those pins while flashing.

## Install

1. Download the [source ZIP](https://github.com/jekeam/esphome-mia-co2/archive/refs/heads/main.zip) and extract it. Copy [mia-co2.yaml](mia-co2.yaml), [mia.h](mia.h) and [mia_data.h](mia_data.h) to the same ESPHome configuration directory. In Home Assistant this is usually `/config/esphome/`.
2. Merge the entries in [secrets.example.yaml](secrets.example.yaml) into your local `secrets.yaml`. Replace all placeholders. Generate an API key with `openssl rand -base64 32`. If upgrading an existing ESPHome node, keep its name, API key and OTA password.
3. Set `timezone` in the YAML to your local IANA zone. The example uses UTC. Check the wiring above.
4. In ESPHome Device Builder, run **Validate** and **Install**. Use **Wirelessly** for a reachable node already running ESPHome with matching credentials. A stock clock may require a wired first flash. Back up stock firmware and check the flashing method for your board first.
5. Add the node to the ESPHome integration in Home Assistant. Dashes appear until the first sensor reading or time sync.

For a command-line build, run these commands from the configuration directory.

```sh
esphome config mia-co2.yaml
esphome compile mia-co2.yaml
```

## Home Assistant controls

| Slider | Default |
| --- | --- |
| Day Brightness | 80% |
| Night Brightness | 10% |
| Night Start Hour | 22 |
| Night Stop Hour | 7 |

Brightness changes take effect within a second for the active mode. At 0% the backlight turns off and measurements continue. Equal start and stop hours disable night mode. The device stores settings in flash.

## Adapting the firmware

- [mia-co2.yaml](mia-co2.yaml) defines the sensor, time, network, backlight and Home Assistant controls.
- [mia.h](mia.h) drives the ST7789V directly. Adjust `X_OFFSET` and `Y_OFFSET` for panel alignment or try `MADCTL = 0x08` if red and blue are swapped. Keep the hardware SPI bus dedicated to the display.
- [mia_data.h](mia_data.h) contains the packed artwork, glyphs and motion data. The renderer targets a 240 × 240 panel.

This repository contains source code. The six scenes were checked in a local simulation. The public configuration still needs an ESPHome build and validation on your board.
