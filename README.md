# Weather station

ESP32 weather station for the HETIC weather network: it reads temperature and humidity,
shows them on six LEDs and sends them to the hub over MQTT.

## Wiring

| Part | ESP32 pin | Notes |
|---|---|---|
| LED temperature blue | GPIO 16 (RX2) | pin → 220 Ω resistor → LED → GND |
| LED temperature green | GPIO 17 (TX2) | pin → 220 Ω resistor → LED → GND |
| LED temperature red | GPIO 18 | pin → 220 Ω resistor → LED → GND |
| LED humidity blue | GPIO 19 | pin → 220 Ω resistor → LED → GND |
| LED humidity green | GPIO 21 | pin → 220 Ω resistor → LED → GND |
| LED humidity red | GPIO 22 | pin → 220 Ω resistor → LED → GND |
| Push button (12 mm) | GPIO 4 | other leg to GND, internal pull-up |
| DHT11 module, `out` | GPIO 23 | `+` to 3V3, `-` to GND; the module has its own pull-up |

The Wokwi diagram is `station/diagram.json`, exported as `station/wiring.png`:

![Wiring diagram exported from Wokwi](station/wiring.png)

The real board:

![Photo of the station on its breadboard](station/photo-station.jpg)

**The diagram shows a DHT22, the real station uses a DHT11.** Wokwi has no DHT11 part.
The DHT22 has the same pins, so the wiring is identical, but the two sensors do not send
their data the same way: running the simulation with the DHT11 code gives wrong readings.

## Tests

- `tests/wiring_test`: lights the LEDs one by one and reports the button, to check the wiring.
- `tests/sensor_test`: checks the LED ranges on their limits, then reads the sensor every 2 s.
  `test_output.txt` holds a run on the real board.
