# SmartShunt Telemetry Bridge

An isolated marine battery telemetry bridge for Uncrewed Surface Vessels (USVs) built around a **Waveshare ESP32-S3-ETH** (onboard W5500 Ethernet). It reads real-time battery telemetry from two **Victron SmartShunt 500A** monitors over galvanically isolated VE.Direct serial links, streams combined JSON telemetry over Ethernet UDP, and hosts a 100% offline WebGUI over both Ethernet and a built-in Wi-Fi Access Point.

---

## Justification

Many Uncrewed Surface Vessels (USVs) rely on Lithium Iron Phosphate (LiFePO4) battery banks to power the entire vessel, including high-current loads such as a diesel engine starter motor. Unlike traditional marine lead-acid batteries—whose state of charge (SOC) can be reliably estimated from resting voltage—LiFePO4 batteries have a very flat discharge curve, making voltage-based SOC monitoring ineffective until the battery is nearly depleted.

Furthermore, LiFePO4 batteries use an internal Battery Management System (BMS) that automatically disconnects output if internal cell voltage drops below a set threshold. When a high-current load like the diesel starter motor is engaged, battery voltage temporarily sags before rebounding to its resting level. As the battery discharges, this voltage sag becomes more severe even while resting voltage remains steady, eventually triggering a sudden BMS disconnect and cutting power to the vessel—even when usable low-current capacity still remains.

By continuously tracking current flowing into and out of each battery, SmartShunts provide an accurate, real-time SOC reading so operators always know the exact remaining capacity and can prevent unexpected power loss.

---

## Components

- **Battery Monitors:** 2× Victron SmartShunt 500A
  - Senses, logs, and reports battery voltage and current
  - Bluetooth and 3.3 V TTL VE.Direct serial connection (19200 baud, 8N1)
- **Controller:** Waveshare ESP32-S3-ETH (with optional PoE Module (B))
  - Interfaces with both SmartShunts via isolated hardware UARTs
  - Onboard W5500 RJ45 Ethernet port allows direct communication with the vessel's onboard network
  - Built-in Wi-Fi Access Point allows viewing telemetry directly if vessel network telemetry is unavailable
- **Galvanic Isolators:** 2× ADuM1201 dual-channel magnetic digital isolators
  - Provides a magnetic isolation barrier between each SmartShunt and the ESP32 TTL serial connection, preventing ground loops and high-current fault paths
- **Power Supply:** 24 VDC → 5 VDC Isolated DC-DC Buck Converter (e.g., MEAN WELL DDR-15G-5, 9–36 VDC input, 5 VDC / 3 A output, 1 A–2 A fused)
  - Steps the vessel's 24 VDC battery supply down to a stable, isolated 5 VDC for the ESP32-S3
  - Wide 20–30 VDC input range handles direct battery bus voltage swings

---

## Wiring

![Dual SmartShunt to Ethernet Wiring Diagram](docs/images/wiring_diagram.jpg)

> [!WARNING]
> **Do not rely on wire colors on third-party JST-PH 2.0 mm pigtails.** Always verify pin positions with a multimeter before connecting to a SmartShunt, and confirm there is **no continuity** between Shunt GND and ESP32 GND across the ADuM1201 isolators.

### Pin Assignments

| Function | SmartShunt (JST-PH 2.0 mm) | ADuM1201 (Shunt Side) | ADuM1201 (ESP32 Side) | ESP32-S3 Pin |
|---|---|---|---|---|
| Shunt Power / GND | Pin 4 (3.3 V) / Pin 1 (GND) | VDD2 / GND2 | — | — |
| ESP32 Power / GND | — | — | VDD1 / GND1 | 3.3 V / GND |
| **Shunt A** Telemetry (Shunt → ESP32) | Pin 3 (TX) | VIA | VOA | **GPIO 17** (`SHUNT_A_RX`) |
| **Shunt A** Sync Cmd (ESP32 → Shunt) | Pin 2 (RX) | VOB | VIB | **GPIO 15** (`SHUNT_A_TX`) |
| **Shunt B** Telemetry (Shunt → ESP32) | Pin 3 (TX) | VIA | VOA | **GPIO 16** (`SHUNT_B_RX`) |
| **Shunt B** Sync Cmd (ESP32 → Shunt) | Pin 2 (RX) | VOB | VIB | **GPIO 18** (`SHUNT_B_TX`) |

*Internal W5500 Ethernet SPI pins (do not connect externally): `MOSI: 11`, `MISO: 12`, `SCLK: 13`, `CS: 14`, `INT: 10`, `RST: 9`.*

---

## Data Output

Telemetry is served in JSON format over HTTP (`/data`) and broadcast over Ethernet UDP every 2 seconds (default port `5000`):

```json
{"VA":"19691","IA":"0","PA":"0","SOCA":"1000","VB":"19654","IB":"0","PB":"0","SOCB":"1000"}
```

| Field | Meaning | Raw Unit | Scaling |
|---|---|---|---|
| `VA` | Channel/Bank A Voltage | mV | ÷ 1000 → V |
| `IA` | Channel/Bank A Current | mA | ÷ 1000 → A |
| `PA` | Channel/Bank A Power | W | W |
| `SOCA` | Channel/Bank A State of Charge | 0.1 % | ÷ 10 → % |
| `VB` | Channel/Bank B Voltage | mV | ÷ 1000 → V |
| `IB` | Channel/Bank B Current | mA | ÷ 1000 → A |
| `PB` | Channel/Bank B Power | W | W |
| `SOCB` | Channel/Bank B State of Charge | 0.1 % | ÷ 10 → % |

*(UDP packets transmit `VA`, `IA`, `SOCA`, `VB`, `IB`, `SOCB`; the `/data` HTTP endpoint includes `PA` and `PB` as well.)*

---

## WebGUI

The ESP32 broadcasts an open Wi-Fi access point (**`SmartShuntBridge`** at `http://192.168.4.1`) that any phone or computer can connect to for viewing the offline WebGUI. The same dashboard is also available on the vessel's onboard network via the ESP32 RJ45 Ethernet port (default static IP `http://172.30.0.65`).

![Annotated SmartShunt WebGUI](docs/images/webgui_annotated.jpg)

### Network Defaults

| Setting | Default |
|---|---|
| Ethernet Static IP | `172.30.0.65` (Gateway `172.30.0.1`, Subnet `255.255.255.0`) |
| UDP Target | Subnet broadcast (`172.30.0.255`) on port `5000` |
| Wi-Fi Access Point | `SmartShuntBridge` (`192.168.4.1`, open, captive portal) |

All Ethernet IP and UDP target settings are saved to ESP32 Non-Volatile Storage (`Preferences`) via the WebGUI and persist across power cycles and firmware updates.

---

## Installation

The SmartShunts are IP65 rated, and all components are housed inside a custom 3D-printed enclosure to form a single installable module:

- Components are secured inside the enclosure using brass **heatset inserts**
- The Waveshare ESP32-S3-ETH is held in a custom **3D-printed low-profile mount** with corner snap clips, zip-tie loops, and M3 countersunk mounting ears (parametric source in [`hardware/mount/esp32s3_eth_mount.scad`](hardware/mount/esp32s3_eth_mount.scad) and print-ready STLs in [`hardware/mount/esp32s3_eth_mount_v4.stl`](hardware/mount/esp32s3_eth_mount_v4.stl) / [`hardware/mount/esp32s3_eth_mount.stl`](hardware/mount/esp32s3_eth_mount.stl))

![Installed SmartShunt Telemetry Bridge Enclosure](docs/images/enclosure_installed.jpg)

---

## Repository Layout

```text
SmartShunt-Telemetry-Bridge/
├── platformio.ini                   # PlatformIO config (ESP32 Arduino Core 3.2.1 via pioarduino)
├── src/
│   └── main.cpp                     # ESP32-S3 firmware (VE.Direct parsers, UDP, WebGUI, NVS)
├── hardware/
│   └── mount/
│       ├── esp32s3_eth_mount.scad   # Parametric OpenSCAD mount (clips + zip-tie loops + M3 ears)
│       ├── esp32s3_eth_mount_v4.stl # Final printed mount STL
│       └── esp32s3_eth_mount.stl    # Generated STL from latest .scad
├── docs/
│   └── images/
│       ├── wiring_diagram.jpg       # Full isolated wiring diagram
│       ├── webgui_annotated.jpg     # Annotated offline WebGUI overview
│       └── enclosure_installed.jpg  # Assembled 3D-printed enclosure photo
├── tools/
│   └── udp_listener.py              # Python bench-test UDP telemetry listener
└── README.md
```

---

## Building & Flashing

### PlatformIO (Recommended)

```bash
pio run                 # Build firmware
pio run -t upload       # Flash over USB-C
pio device monitor      # Serial monitor at 115200 baud
```

> [!NOTE]
> The firmware uses the **ESP32 Arduino Core 3.x** `ETH.begin(ETH_PHY_W5500, ...)` API, so `platformio.ini` uses the `pioarduino` platform pinned to release `54.03.21` (Arduino Core 3.2.1) for compatibility with PlatformIO Core 6.1.x.

### Bench Testing the UDP Stream

```bash
python tools/udp_listener.py --port 5000
```
