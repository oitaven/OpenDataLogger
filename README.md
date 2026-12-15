# OpenDataLogger · Arduino UNO R4 WiFi

**Version 1.2.0** · Open source · [MIT License](LICENSE)  
**Ricardo Oitavén (CT1EBQ)** with **Eyla (ChatGPT, OpenAI)** · [Credits](AUTHORS.md)  
**English** · [Português](README.pt.md) · [Installation](INSTALL_PT.md) · [Electrical safety](HARDWARE_SAFETY_EN.md)

> A versatile data logger with a local Web interface: **six analogue inputs (A0–A5)**, **two interrupt-driven digital inputs (D2/D3)**, session recording on **microSD**, timestamps, analysis and live visualisation.

![OpenDataLogger live acquisition and monitoring interface](docs/images/live-acquisition.jpg)

*Live monitoring in the browser. The screenshots illustrate working development builds; some controls and labels have evolved in v1.2.0.*

## What can it do?

| | |
|---|---|
| **Acquisition** | Hardware-timer sampling, interrupt-driven digital edges, configurable analogue channels and NTC conversion. |
| **Digital modes** | All edges with timestamps; debounced digital state; periodic pulse presence. |
| **Recording** | Time-stamped microSD CSV sessions, browser exports and replays. |
| **Visualisation** | Shared time axis, independent channel lanes, cursors, scales, optional analogue graph smoothing. |
| **Tools** | Configurable channels, triggers, alarms, calculated channels, diagnostics and LED matrix. |
| **Connectivity** | Local Wi-Fi Web interface, NTP time synchronisation, fallback access point. |

### Signals on a common timeline

![Independent analogue and digital traces synchronised on a common timeline](docs/images/synchronised-traces.jpg)

*Analogue and digital traces share a time reference. Input names are configurable — the project is not dedicated to a single experiment.*

### Configure, analyse and explore

| Channel configuration | Analysis and alarms |
|:--:|:--:|
| ![Channel settings](docs/images/channel-settings.jpg) | ![Analysis and alarms](docs/images/analysis-and-alarms.jpg) |

### Recording, sessions and playback

| Session management | Recorded session replay |
|:--:|:--:|
| ![Browser sessions](docs/images/browser-sessions.jpg) | ![Replay of analogue and digital traces](docs/images/session-replay.jpg) |

### Hardware, LED matrix and diagnostics

| Arduino UNO R4 WiFi | Integrated LED matrix |
|:--:|:--:|
| ![Arduino UNO R4 WiFi hardware](docs/images/uno-r4-wifi-hardware.jpg) | ![LED matrix displaying a waveform](docs/images/led-matrix-waveform.jpg) |

![System diagnostics and Wi-Fi configuration](docs/images/system-and-wifi.jpg)

*System, timing and network diagnostics. The images are from historical development builds and may differ in detail from the current interface.*

## Quick start

1. Install **Arduino IDE 2** and **Arduino UNO R4 Boards**. Select **Arduino UNO R4 WiFi**.
2. Clone this repository or download the source ZIP. Keep the `.ino` and `.h` files together in a folder named `OpenDataLogger`.
3. Copy `arduino_secrets.h.example` to **`arduino_secrets.h`** and fill in your private Wi-Fi and administration credentials. The real secrets file is excluded from Git.
4. Open `OpenDataLogger.ino`, then select **Verify → Upload**. Read the local IP address in Serial Monitor (**115200 baud**).
5. Open that IP address in your browser. Try **DEMO** without sensors, or select real acquisition after building safe input interfaces. With a valid microSD, recording starts automatically by default; stop recording before editing channel settings.

Full instructions: [INSTALL_PT.md](INSTALL_PT.md) · [Digital modes and filters](MODOS_E_FILTROS_PT.md) · [Known limitations](LIMITACOES_PT.md).

## ⚠️ Electrical safety: external input hardware is mandatory

**You must design and validate all signal-conditioning, protection and, where required, galvanic isolation hardware. OpenDataLogger software does not provide electrical protection.**

- **Analogue A0–A5**: use signals **between 0 and 5 V DC**, relative to board GND.
- **Digital D2/D3**: use **0–5 V logic**, relative to board GND.
- **GPIO when driving outputs**: **8 mA per pin** is the published output-current figure; this does *not* allow injecting 8 mA into an input.
- **ESP32-S3-specific GPIO**: **3.3 V logic**; do not treat these as 5 V inputs.
- **Never connect mains, negative voltages, 12/24 V industrial signals or other hazardous signals directly to the Arduino inputs.** Choose appropriate dividers, buffers, protective circuits, isolated sensors or optocouplers, taking fault conditions and ratings into account.

Read [Hardware safety and pin limits](HARDWARE_SAFETY_EN.md) / [Segurança eléctrica](HARDWARE_SAFETY_PT.md). [Official UNO R4 WiFi datasheet](https://docs.arduino.cc/resources/datasheets/ABX00087-datasheet.pdf).

## Release and development

- **Current version:** [v1.2.0](https://github.com/oitaven/OpenDataLogger/releases/tag/v1.2.0) · [Release notes](RELEASE_NOTES_1.2.0_PT.md)
- **Continuous build:** [Arduino UNO R4 WiFi workflow](.github/workflows/compile-uno-r4.yml)
- **Licence and authorship:** [MIT](LICENSE) · [Ricardo Oitavén and Eyla](AUTHORS.md)
- **Security:** [SECURITY.md](SECURITY.md) · local trusted networks only; HTTP is not encrypted.
- **Future interface improvements:** [ROADMAP.md](ROADMAP.md)
- **Historical technical records:** [Documentation archive](docs/README.md) (legacy changelogs, test plans and earlier experimental notes).

**Known trade-offs:** WiFiS3 file downloads can be around 6–8 KB/s; occasional Web pauses are possible. The Arduino is not certified metrological, industrial or safety instrumentation. Processed digital modes may omit individual edges from CSV; use **all-edge recording** when timing of every transition matters.

**Project initiated and maintained by Ricardo Oitavén (CT1EBQ), with AI-assisted software development, diagnosis and documentation by Eyla (ChatGPT/OpenAI).**
