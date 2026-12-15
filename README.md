# OpenDataLogger — Arduino UNO R4 WiFi

**Version 1.2.0 (15 December 2026)** · MIT License  
**Ricardo Oitavén / CT1EBQ — with Eyla (ChatGPT, OpenAI)** · [Authorship and credits](AUTHORS.md)

OpenDataLogger is a local-network data acquisition, logging and analysis project for the **Arduino UNO R4 WiFi**. It supports six analogue inputs (A0–A5), two interrupt-driven digital inputs (D2/D3), a built-in Web interface and optional CSV logging to a microSD card. The application is generic; channel labels, signal types, scales and digital processing are configurable.

This is the **1.2.0 public source release**, based on real UNO R4 WiFi hardware trials. The final change from rc3 is confined to the Web notification (dismiss button, 10-second automatic close, and a compact pending-changes reminder), release identification and documentation. The firmware acquisition, interrupts, FIFO, Wi-Fi, NTP, SD and digital modes are unchanged from the tested rc3. The final rebuilt release has passed source-level regression tests; compile/flash it with Arduino IDE as usual.

## Hardware safety — mandatory input protection

**Users must design and validate suitable external input-conditioning and galvanic isolation hardware.** On the Arduino UNO R4 WiFi, **analogue A0–A5 and digital D2/D3 are 0–5 V inputs relative to GND**; never apply negative voltages, voltages above 5 V, or mains voltage directly. The RA4M1 GPIO current rating is **8 mA per pin** when used to drive a load; this does not mean inputs can absorb 8 mA. The ESP32-S3 header pins operate at **3.3 V**, not 5 V. The board's 6–24 V VIN input is for power, not sensing.

**Mains / hazardous circuits require properly rated galvanically isolated interfaces** and safe electrical installation. See [Electrical safety (English)](HARDWARE_SAFETY_EN.md) and [Segurança eléctrica (Português)](HARDWARE_SAFETY_PT.md). [Arduino UNO R4 WiFi official datasheet](https://docs.arduino.cc/resources/datasheets/ABX00087-datasheet.pdf).

## Quick start

1. Install **Arduino UNO R4 Boards**, select **Arduino UNO R4 WiFi** in Arduino IDE 2 (the GitHub workflow targets Arduino Renesas UNO core **1.6.0**).
2. Copy `arduino_secrets.h.example` to `arduino_secrets.h`, set both Wi-Fi SSIDs/passwords and strong private AP/admin credentials. **Never publish `arduino_secrets.h`.**
3. Open `OpenDataLogger.ino`, run **Verify** then **Upload**; open Serial Monitor at **115200 baud**.
4. Open the IP announced in Serial Monitor. If the device starts its fallback AP, join the configured AP and use the IP printed there.
5. Choose **DEMO** to explore without connecting sensors; choose **AQUISIÇÃO REAL** for physical inputs. If a valid microSD card is available, recording starts automatically by default; stop it in **Sessões** before editing channel settings.

Full instructions: [INSTALL_PT.md](INSTALL_PT.md). Signals and filters: [MODOS_E_FILTROS_PT.md](MODOS_E_FILTROS_PT.md). Limitations and security: [LIMITACOES_PT.md](LIMITACOES_PT.md). Change log: [RELEASE_NOTES_1.2.0_RC3_PT.md](RELEASE_NOTES_1.2.0_RC3_PT.md).

## Features

| Area | Capability |
|---|---|
| Analogue input | Six ADC channels, 100 ms–10 s nominal sample intervals, voltage/NTC/configurable scaling |
| Digital input | D2 and D3 interrupts; three selectable modes: all edges, stable state, periodic-pulse presence |
| Ring buffer | Acquisition queue with 128 slots (127 usable); 3072-byte recent Web history; separate digital-event ring |
| Logging | Optional SPI microSD, CSV files with timestamps, sample/event records and session metadata |
| Time | UDP NTP, browser time fallback; monotonic times for data recorded before absolute time is available |
| Web | Live chart, session browser, history navigation, exports/imports, triggers, alarms and LED matrix |
| Display filters | Optional analogue *graph-only* smoothing (off/1/3/10 s) and minimum Y-axis span |

**Digital-mode semantics:** physical edge counters still run in every mode; the CSV in processed modes does **not** necessarily contain every physical edge. Select *Registo integral de flancos* when individual edges and timings matter. See the filters document.

## Channel editing while microSD is recording

The firmware deliberately refuses configuration changes while a microSD file is open, to avoid mixing incompatible layouts in one CSV. The Web interface displays a warning with a **close button** that automatically disappears after **10 seconds**, while a compact pending-changes reminder remains, and lets you navigate away (including to **Sessões**) and **does not silently apply** pending channel edits. Return to **Canais** after stopping the recording, then apply the edits. Do not refresh the browser with unsaved edits, as the in-page draft is not persistent.

## Quality and limits

The project is a data logger and experiment platform, **not certified laboratory, safety or industrial instrumentation**. It has been exercised on an UNO R4 WiFi for analogue acquisition, digital inputs and SD/Wi-Fi recording. Some HTTP calls can block for seconds; CSV downloads may operate at approximately **6–8 KB/s** depending on the network and firmware. The MCU cannot guarantee lossless capture under every combination of high event rate, long Wi-Fi call and SD I/O. Inspect `queueDropsRuntime`, `missedSlots`, and SD diagnostic counters when losslessness is required.

**Electrical safety:** never connect mains directly to Arduino pins. Use correctly rated, isolated interfaces for hazardous voltages. The Arduino logic I/O and microSD interfaces have specific voltage limitations; use an appropriately level-shifted SD module.

**Security:** plain HTTP is used. Keep the device on a trusted local network; do not expose its Web server to the Internet. Device-configuration endpoints are not generally authenticated and EEPROM-stored credentials are not encrypted. See [LIMITACOES_PT.md](LIMITACOES_PT.md).

## Building and contributing

- HTML/CSS/JS source: `WebPage.html`; regenerate gzip header with `python3 tools/build_webpage.py` after edits.
- Browser tests: `node tests/test_120_channel_warning.js`, `node tests/test_rc3_channel_navigation.js` and other `tests/*.js` scripts.
- Firmware tests in `tests/*.py`; many use a local C++ compiler and simulator mocks.
- GitHub Actions workflow: `.github/workflows/compile-uno-r4.yml` (firmware build on the Arduino Renesas toolchain).
- License: [LICENSE](LICENSE). Contributions: [CONTRIBUTING.md](CONTRIBUTING.md).

Earlier experimental changelogs and technical notes are retained in this archive for history. The older `README_PRE_1_2_0.md` describes prior releases and is **not the reference for 1.2.0**. Future work (including a visual redesign and advanced timeline interaction) is tracked in [ROADMAP.md](ROADMAP.md).
