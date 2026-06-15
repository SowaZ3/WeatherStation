<p align="center">
  <img src="./photo.png" alt="Weather Station preview" width="420">
</p>

<h1 align="center">ESP32 Weather Station</h1>

This Arduino sketch turns an ESP32 with an MCUFRIEND-compatible TFT display into a compact weather station. It connects to Wi-Fi, downloads current weather data from the Open-Meteo API, and shows a simple full-screen dashboard with custom icons.

## Features

- Displays the current temperature, wind speed, weather condition, and update time
- Uses Open-Meteo current weather data over HTTPS
- Lets you switch between five predefined cities with a hardware button
- Refreshes weather data automatically every 10 minutes
- Draws lightweight weather icons directly on the TFT screen

## Default Cities

The sketch includes the following locations:

- Mexico City
- Miami
- Warszawa
- Lublin
- Tokyo

The startup city is controlled by `DEFAULT_CITY_INDEX` in `user_special.h`.

## Hardware Notes

This project is configured for an ESP32 board using an 8-bit parallel MCUFRIEND-style TFT shield. The pin mapping is defined in `mcufriend_special.h`.

Important pins used by the sketch:

- `BTN_NEXT` on GPIO `5` cycles through the cities
- `LCD_RD` is held high on GPIO `2`
- The TFT data and control pins are mapped for a TTGO D1 R32 / UNO-shield style layout

## Software Dependencies

Install these Arduino libraries before uploading:

- `WiFi` and `WiFiClientSecure` for network access
- `HTTPClient` for HTTPS requests
- `ArduinoJson` for parsing API responses
- `MCUFRIEND_kbv` for the TFT display

## Configuration

Wi-Fi credentials and the default city are stored in `user_special.h`:

```cpp
#define WIFI_SSID     "your-ssid"
#define WIFI_PASSWORD "your-password"
#define DEFAULT_CITY_INDEX 2
```

Update these values before flashing ESP32.

## How It Works

1. The ESP32 connects to Wi-Fi in station mode.
2. Then it requests current weather data from Open-Meteo for the selected city.
3. The JSON response is parsed into a `CurrentWeather` structure.
4. The TFT screen is redrawn with fresh values and a matching weather icon.
5. Pressing the button loads the next city immediately.

## File Overview

- `sketch_oct21a.ino` - main application logic, API handling, UI drawing, and button handling
- `mcufriend_special.h` - custom TFT pin mapping for the ESP32 parallel bus
- `user_special.h` - local configuration for Wi-Fi and the default city

## Notes

- The sketch uses `client.setInsecure()`, so TLS certificates are not validated.
- Some on-screen labels in the current code are in Polish language.
- The city list is hardcoded and can be extended directly in `sketch_oct21a.ino`.
