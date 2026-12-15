# OpenDataLogger 1.0.4 experimental — microSD history

**Made by Ricardo Oitavén & Eyla IA**

This revision separates live RAM monitoring from a fixed historical view populated by timestamped microSD CSV files. Back/Forward load older/newer time windows without pausing device acquisition. **Now** returns to live mode.

New diagnostics expose logged frame count, buffered bytes, physically written bytes, write age and FAT data-area capacity. Files rotate hourly or before 1 GB. An active recording interrupted by a channel layout or operation-mode change is resumed in a new file, but a manual stop remains stopped.

**Important limitations:** This is an experimental, hardware-untested build. History API requests read bounded windows (up to 24 h; up to 2,200 returned records per file); wide windows may thin analog samples, potentially hiding short analog spikes *in the chart*, never in the raw files. Digital events remain separate. Only files with valid absolute timestamps can be joined across reboots. FAT total capacity is reported, not actual free space. SD file access may slow the Web UI; validate IRQ/FIFO and SD write counters on real hardware. A long-term timebase beyond `millis()` rollover and a peak-preserving time index are future requirements.

Endpoints: `/api/sd/status`, `/api/sd/catalog`, `/api/sd/history?file=ODL0000.CSV&from=<epochSeconds>&to=<epochSeconds>&step=<milliseconds>`. Existing CSV and binary live APIs remain unchanged.
