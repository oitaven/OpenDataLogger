# Electrical safety and input conditioning — OpenDataLogger 1.2.0

**WARNING: USERS MUST DESIGN, BUILD AND VERIFY APPROPRIATE INPUT CONDITIONING AND ISOLATION HARDWARE** to ensure that every signal reaching the Arduino UNO R4 WiFi remains within the board's electrical ratings. OpenDataLogger firmware provides **no universal overvoltage protection, galvanic isolation or sensor interface**.

## Electrical limits of the inputs used

| OpenDataLogger pin | Normal signal range | Important details |
|---|---|---|
| **A0–A5 analogue inputs** | **0 to 5 V DC relative to GND** | Nominal ADC measurement range with default 5 V reference. Do not apply negative voltages or signals above the 5 V logic supply. |
| **D2/D3 digital inputs** | **0 to 5 V DC relative to GND** | 5 V RA4M1 GPIO input logic, **not mains inputs**. Do not apply negative or over-5 V signals. |
| **RA4M1 GPIOs used as outputs** | **Up to 8 mA per GPIO** | Arduino's per-pin current rating. This is **not** a permissible current to force into an input, nor permission to drive power loads directly. |
| **ESP32-S3 header pins** | **3.3 V logic** | Do not connect 5 V directly to the ESP32-S3's pins. These differ from the UNO header pins connected to the 5 V RA4M1. |

**0–5 V is the normal operating signal range, not a transient / absolute maximum rating.** The **6–24 V VIN** rating is for powering the board, **not measuring signals**.

Use properly rated input dividers, buffers, protection components and signal conditioning; a simple voltage divider does not provide galvanic isolation. For **mains voltage (including 230 V AC)** or other hazardous circuits, use correctly certified isolated interfaces, appropriate enclosure and safe installation practices. **Never connect live, neutral, mains terminals or hazardous voltage directly to A0–A5, D2/D3 or GND.** Verify optocoupler outputs, pull-ups, current, spikes and startup behavior. Work with power removed. Ensure SPI microSD modules use suitable power and level conversion.

Users are responsible for electrical design, assembly and safety validation. This project is not safety-rated or certified test instrumentation.

**Official sources:** [Arduino UNO R4 WiFi](https://docs.arduino.cc/hardware/uno-r4-wifi/) · [UNO R4 WiFi datasheet](https://docs.arduino.cc/resources/datasheets/ABX00087-datasheet.pdf) · [UNO R4 WiFi guide](https://docs.arduino.cc/tutorials/uno-r4-wifi/cheat-sheet).
