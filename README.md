<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/logo-dark.svg">
  <img src="docs/readme/logo-light.svg" width="84" height="84" alt="Taskbar Vitals logo">
</picture>

<h1>Taskbar Vitals</h1>

<p>
  <strong>See the battery of your wireless mouse, headset, keyboard and controller right on the Windows taskbar, with CPU, GPU and RAM next to it.</strong>
</p>

<p>
  <a href="https://github.com/symNistaken/TaskbarVitals/releases/latest"><img src="https://img.shields.io/github/v/release/symNistaken/TaskbarVitals?style=flat-square&label=Latest%20Release&color=0078d4" alt="Latest release"></a>
  <a href="https://github.com/symNistaken/TaskbarVitals/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/symNistaken/TaskbarVitals/build.yml?branch=main&style=flat-square&label=Windows%20CI" alt="Windows CI build status"></a>
  <a href="https://symnistaken.github.io/TaskbarVitals/compatibility.html"><img src="https://img.shields.io/badge/Hardware_Matrix-85_Families-2ea44f?style=flat-square" alt="Searchable 85-family hardware compatibility matrix"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/symNistaken/TaskbarVitals?style=flat-square&color=555555" alt="GPL-3.0-or-later license"></a>
  <a href="https://buymeacoffee.com/symnistaken"><img src="https://img.shields.io/badge/Buy%20Me%20a%20Coffee-symnistaken-FFDD00?style=flat-square&logo=buy-me-a-coffee&logoColor=black" alt="Buy Me a Coffee"></a>
  <a href="https://x.com/symnistaken"><img src="https://img.shields.io/badge/X-@symnistaken-000000?style=flat-square&logo=x&logoColor=white" alt="Follow @symnistaken on X"></a>
</p>

<p>
  <a href="#installation-smartscreen--update-verification">Install</a> ·
  <a href="#taskbar-layouts--live-sparkline-hover-cards">Taskbar Modes</a> ·
  <a href="#control-center">Control Center</a> ·
  <a href="#system-readings">System Readings</a> ·
  <a href="#supported-hardware">Supported Hardware</a> ·
  <a href="#cli--local-json-pipe">CLI &amp; Pipe</a> ·
  <a href="SECURITY.md">Security</a>
</p>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="Taskbar Vitals dual-strip Windows taskbar preview showing CPU, RAM, GPU clocks, VRAM, NVMe storage, and network metrics on the left and peripheral batteries beside the clock" width="960">
</picture>

<p><em>Dual-strip Windows taskbar overview: System Vitals on the left, wireless peripheral batteries beside the clock.</em></p>

</div>

---

> **Quick Start:** Grab **[TaskbarVitals-Setup](https://github.com/symNistaken/TaskbarVitals/releases/latest)** (`v2.3.1`) and pick **Install for me only** (no administrator rights needed), or extract the portable ZIP (`TaskbarVitals.exe` runs standalone). Packaging manifests for **winget** and **Scoop** live under [`installer/packaging/`](installer/packaging/README.md).
>
> *Note on first run:* Releases are unsigned open-source builds, so Defender SmartScreen may ask for **More info → Run anyway** (auto-updates verify offline ECDSA P-256 `SHA256SUMS.txt.sig` signatures).

---

## What it does

<p align="center"><img src="docs/readme/demo.gif" alt="Taskbar Vitals v2.1.3 walkthrough showing live Glass Dark hover cards on the taskbar, the unified Control Center tabs, theme switching, and quiet hours" width="840"></p>

- **Battery levels on the taskbar** for wireless mice, headsets, keyboards, controllers, AirPods and more across 85 brand and protocol families.
- **CPU, GPU, RAM, VRAM, SSD and network** readings next to them, turned on individually.
- **Clean RAM** in one click from the quick menu or the Control Center, clearing the same Windows memory lists as Mem Reduct.
- **Hover any item** for a 3-minute live sparkline, a 24-hour discharge curve and a remaining-runtime forecast.
- **One Control Center window** in Glass Dark or Fluent Acrylic for live charts, 365-day wear stats, quiet hours and one-click taskbar presets.
- **Free, open source, no ads, no account, no telemetry.** One native C++17 binary around 3 MB.

Taskbar Vitals started as a continuation of [BatteryHub](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor) by krisgfx9 after its GitHub repository went away, and grew from there.

> **Built together with the community.** Every supported device exists because someone reported it or tested it. If your device is missing, shows a wrong level, or you spot a bug, please [open an issue](https://github.com/symNistaken/TaskbarVitals/issues/new/choose) (attach the output of `TaskbarVitals.exe --report`). Pull requests, translations and any other contributions are just as welcome: see [Contributing](CONTRIBUTING.md).

---

## Taskbar Layouts & Live Sparkline Hover Cards

All captures below come directly from Windows 11 with zero mockups.

| Taskbar Strips &amp; Glass Dark Hover Cards | Highlights |
|---|---|
| <p align="center"><img src="docs/screenshots/strip-vitals.png" alt="1-row System Vitals strip showing colored CPU, RAM, GPU clocks, VRAM, NVMe storage, and Network metrics"><br><em>System Vitals (left): CPU, RAM, GPU + 2055MHz clock, VRAM, SSD °C, Net ↓/↑</em></p><p align="center"><img src="docs/screenshots/strip-batteries.png" alt="1-row Wireless Batteries strip beside the clock with Razer green glow and charging phone"><br><em>Wireless Batteries (clock): Razer headset 45%, Viper V3 Pro 35%, AULA 100%, phone 29% ⚡</em></p> | **Precision 1-Row + Live Graphs:** Colored vector glyphs, per-metric fill bars, and 19 brand accents. Hover any item for a live 3-minute system sparkline or 24-hour peripheral discharge curve. |
| <p align="center"><img src="docs/screenshots/hover-cpu.png" alt="Windows 11 Glass Dark CPU hover card showing 12% load, 64°C package temperature, 20W power draw, and a 3-minute live sparkline above the taskbar strip" width="380"><br><em>CPU Hover Card: 12% load, 64 °C, 20 W &amp; 3-minute live sparkline</em></p> | <p align="center"><img src="docs/screenshots/hover-device.png" alt="Windows 11 Glass Dark hover card for Razer Barracuda X (2022) showing 40%, ~3 d 12 h runtime forecast, and 24-hour discharge curve above the taskbar strip" width="380"><br><em>Device Hover Card: 24h curve, dashed runtime forecast &amp; taskbar strip</em></p> |

<details>
  <summary><strong>Compare Compact 2-Row, Stacked, and Radial Ring taskbar layout captures</strong></summary>
  <br>
  <table>
    <tr>
      <th>Layout Mode</th>
      <th>Windows Capture</th>
    </tr>
    <tr>
      <td><strong>Compact 2-Row Layout</strong><br>Packs 6–7 system vitals into roughly half the horizontal taskbar width.</td>
      <td align="center"><img src="docs/screenshots/strip-vitals-2row.png" alt="Compact 2-row System Vitals taskbar layout"></td>
    </tr>
    <tr>
      <td><strong>Icons Above Values (Narrower)</strong><br>Places crisp vector glyphs above telemetry strings and device percentages.</td>
      <td align="center">
        <img src="docs/screenshots/strip-vitals-stacked.png" alt="Stacked System Vitals icons above telemetry values"><br><br>
        <img src="docs/screenshots/strip-batteries-stacked.png" alt="Stacked wireless battery icons above percentages">
      </td>
    </tr>
    <tr>
      <td><strong>Ring Style (Battery Arcs)</strong><br>Minimalist circular arc gauges beside the clock with blue charging arcs.</td>
      <td align="center"><img src="docs/screenshots/strip-batteries-ring.png" alt="Radial circular battery ring gauges on Windows taskbar"></td>
    </tr>
  </table>
</details>

---

## Control Center

Left-click any taskbar item or tray icon to open the single **Control Center** window (right-click opens a compact quick menu for Refresh, Speed Test, and Exit). It defaults to **Glass Dark** and offers three live-switchable **Fluent Acrylic** themes (`Dark`, `Light`, and `System`) synced across hover cards, the quick menu, and the in-game corner alert.

Navigate with `Ctrl+1..5`, refresh with `F5` / `Ctrl+R`, go back with `Alt+Left` / `Backspace`, or drag the scrollbar. Window size and monitor position are remembered automatically.

| | |
|---|---|
| <p align="center"><img src="docs/screenshots/hub-overview.png" alt="Taskbar Vitals v2.1.3 Control Center Overview tab in Glass Dark showing live system summary tiles and peripheral cards with 24-hour micro-sparklines" width="440"><br><em><strong>Overview:</strong> Live system summary tiles and per-device 24-hour micro-sparklines.</em></p> | <p align="center"><img src="docs/screenshots/hub-devices-chart.png" alt="Devices & History Details & Chart sub-tab showing 24h, 7d, and 30d discharge curves, drain rate, and CSV export" width="440"><br><em><strong>Devices &amp; History (Details &amp; Chart):</strong> 24h / 7d / 30d curves, drain rate, 365-day wear &amp; CSV export.</em></p> |
| <p align="center"><img src="docs/screenshots/hub-devices-manage.png" alt="Devices & History Manage & Order sub-tab showing device reordering arrows, per-device actions, ignored devices, and visibility toggles" width="440"><br><em><strong>Devices &amp; History (Manage &amp; Order):</strong> Reorder devices, rename, set per-device alerts, or manage ignored gear.</em></p> | <p align="center"><img src="docs/screenshots/hub-vitals.png" alt="System Vitals Live Monitor sub-tab showing real-time graphs for CPU, RAM, GPU clocks and VRAM, Storage °C, Network speed test, and Laptop battery" width="440"><br><em><strong>System Vitals (Live Monitor):</strong> Real-time graphs for CPU, RAM, GPU clocks, NVMe, Network &amp; Laptop battery.</em></p> |
| <p align="center"><img src="docs/screenshots/hub-appearance.png" alt="Appearance tab showing the Live taskbar preview, Glass Dark theme selector, Quick presets, display mode, and strip placement" width="440"><br><em><strong>Appearance:</strong> Live taskbar preview, window themes, quick presets, strip placement &amp; icon styles.</em></p> | <p align="center"><img src="docs/screenshots/hub-settings-alerts.png" alt="Settings Alerts sub-tab showing battery charge limits, alert sounds, Quiet hours, in-game OSD options, and Test in-game alert & sound" width="440"><br><em><strong>Settings (Alerts):</strong> Charge limits, Quiet hours, in-game corner OSD &amp; live alert sound test.</em></p> |

<details>
  <summary><strong>Compare Glass Dark (default) and Fluent Acrylic (Dark) window themes</strong></summary>
  <br>
  <table>
    <tr>
      <th>Glass Dark (Default)</th>
      <th>Fluent Acrylic (Dark)</th>
    </tr>
    <tr>
      <td align="center"><img src="docs/screenshots/hub-appearance.png" alt="Control Center in Glass Dark theme" width="440"></td>
      <td align="center"><img src="docs/screenshots/hub-theme-acrylic.png" alt="Control Center in Fluent Acrylic Dark theme" width="440"></td>
    </tr>
  </table>
</details>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/readme/states-dark.svg">
    <img src="docs/readme/states-light.svg" alt="Taskbar Vitals indicator states: active percentage, low alert, fast charging, fully charged while plugged in, standby/asleep, and multi-device caption" width="960">
  </picture>
</p>

### Alerts, Presets &amp; Backups

- **Quiet hours (`Settings → Alerts`):** Silence alert sounds and desktop notifications during a nightly schedule (`22:00–08:00`, `23:00–07:00`, `00:00–08:00`) or automatically `During full-screen apps`. In-game corner overlays still show when enabled.
- **Multi-monitor smart in-game OSD &amp; live test (`Settings → Alerts`):** Click-through low-battery banners default to **Only in full screen** (*Smart Auto* routes alerts to a free secondary monitor, or choose **Full screen (game monitor)** / **Always** and any corner). Click **Test in-game alert &amp; sound** to preview the overlay and alert chime immediately. Borderless fullscreen works reliably; exclusive fullscreen DirectX modes may still sit above desktop overlays.
- **One-click taskbar presets (`Appearance → Quick presets`):** Switch between **Minimal** (clean 1-row battery icons), **Compact** (2-row layout with CPU, RAM, and colors), and **Gamer** (2-row layout with CPU, RAM, GPU, temperatures, and in-game alerts).
- **Full-screen game poll throttle (`Settings → Tracking & Polling`):** Enabled by default (`SHQueryUserNotificationState` + fullscreen detection) to stretch wireless peripheral polling to 5 minutes or more while gaming.
- **JSON backup &amp; safe reset (`Settings → General → Advanced & Backup`):** Export or import settings (including `UiTheme` and `QuietHours`, excluding Windows startup keys), or click **Reset settings to defaults...** to restore defaults while keeping your UI language, battery history, and Windows startup setting.

---

## System Readings

System vitals sample every **2 seconds** (configurable under **System Vitals → Taskbar &amp; Options**). Optional libraries (`pdh.dll`, `dxgi.dll`, `nvml.dll`, `amdadlx64.dll`, `ControlLib.dll`, `iphlpapi.dll`, `winmm.dll`) are delay-loaded on first use and freed immediately when disabled.

| Metric | Measured Values | Underlying Telemetry Path |
|---|---|---|
| **CPU** | Load `%`, package `°C`, package `W` | `GetSystemTimes` + Windows Energy Meter RAPL counters; optional package temp via isolated `TaskbarVitalsTemp.exe` helper using **PawnIO** (`IntelMSR` on Intel, SHA-256 verified `AMDFamily17` SMN on AMD Ryzen `17h–1Ah`, read-only). |
| **RAM + Clean RAM** | Physical memory `%` and `Used / Total GB`, plus a one-click memory cleanup | Direct `GlobalMemoryStatusEx` query with virtually zero overhead. **Clean RAM** (quick menu &amp; Control Center RAM card) clears process working sets, the system file cache, the low-priority standby list and the registry cache, and combines memory lists, through the same `NtSetSystemInformation` calls as Mem Reduct; the standby and modified lists are opt-in because they can freeze the PC for up to a minute. These calls need administrator rights, so each click shows one UAC prompt and runs a short elevated `TaskbarVitals.exe --purge-ram`; the app itself keeps running without administrator rights. |
| **GPU &amp; Clocks** | Engine `%`, `°C`, board `W`, **Core &amp; VRAM clocks (`MHz`)** | Auto-picks discrete/highest-VRAM adapter via DXGI, PDH `GPU Engine`, WDDM `D3DKMTQueryAdapterInfo`, NVIDIA **NVML** (`nvml.dll`), AMD **ADLX** (`amdadlx64.dll`), and Intel **IGCL** (`ControlLib.dll`). |
| **GPU Memory (VRAM)** | Dedicated VRAM `%` and `Used / Total GB` | PDH `GPU Adapter Memory` + DXGI adapter budget queries; independent toggle and strip ordering. |
| **Storage (NVMe / SSD)** | Drive `°C`, busy `%`, `R/W MB/s`, free/total capacity | Zero-admin `IOCTL_STORAGE_QUERY_PROPERTY` temperature (`≥65 °C` amber / `≥75 °C` red), PDH `% Disk Time` &amp; throughput counters, and `GetDiskFreeSpaceExW`. |
| **Network + Speed Test** | Live `↓`/`↑` throughput &amp; built-in HTTP Mbps test | `iphlpapi.dll` `GetIfTable2` counter deltas (skipping loopback, tunnel, filter, and disconnected NICs) plus a one-click WinHTTP speed test inside the Control Center &amp; quick menu. |
| **Laptop Battery** | Percentage `%`, AC/charging icon, signed `±W`, runtime | `GetSystemPowerStatus` + `powrprof.dll` `CallNtPowerInformation(SystemBatteryState)`, instant `PBT_APMPOWERSTATUSCHANGE` refresh, hidden cleanly on desktops. |

**Temperature Colour Presets (`System Vitals → Taskbar & Options`):** Switch between **Standard (`80 / 90 °C`)**, **Laptop (`85 / 95 °C`)**, or **Strict (`70 / 85 °C`)** with matching thermal alerts.

---

## Supported Hardware

> **Browse &amp; Search All 85 Families:** Open the **[Searchable Compatibility Matrix](https://symnistaken.github.io/TaskbarVitals/compatibility.html)** (backed by [`site/devices.json`](site/devices.json)) to filter by vendor, category, model, protocol, physical test status, or `VID:PID`. Run `TaskbarVitals.exe --dump` to inspect your IDs or `TaskbarVitals.exe --report` to request an unlisted device.

Taskbar Vitals communicates strictly in **read-only mode** over HID, USB, Bluetooth / AAP L2CAP, BLE, RFCOMM, or serial receivers, pairing polling with a read-only `HidEventListener` wake watcher:

| Category | Representative Families (`85` Total in Matrix) |
|---|---|
| **Mice** | Logitech, Razer, SteelSeries, Corsair, Pulsar, LAMZU, Endgame Gear, VAXEE, Finalmouse, WLMouse, ZOWIE, Glorious, Hitscan, Ninjutso, Arbiter Studio, ATK / VXE / VGN, MCHOSE, Kysona, DAREU, CROCIRIS / XIBERIA (`36F9:AA20`), IPI PIAO (`372E:1014`), Rapoo VT, RAWM, Incott, Scyrox, Sprime, Darmoshark, EWEADN, Machenike, Redragon / Sinowealth, MSI, Cooler Master, Fantech, Sharkoon, Zenith, Niceboy, Press Play |
| **Keyboards** | Logitech, Razer, ASUS ROG, Keychron (Bluetooth &amp; patched 2.4 GHz), NuPhy (`WH80` &amp; `Halo96 V2`), CHERRY MX 3.0S, AULA (`F75`–`F108 Pro`, `HERO 68 Air`), MCHOSE, ATK / VXE / VGN, Wobkey (`Rainy75 V2`) &amp; PMO / URX / EVO80 (`36B0`), SONiX (`AK820 MAX`, `EA75`, `F108 Pro`), Semico (`1A2C`), Redragon, DAREU, DARKRIM |
| **Headsets, Earbuds &amp; Speakers** | Apple AirPods / Beats (true **1% AAP L2CAP** via bridge drivers or BLE proximity), Sony Headphones (`WH-1000XM3–5`, `WF-1000XM3–5`, `LinkBuds` via RFCOMM), Anker Soundcore (RFCOMM), Samsung Galaxy Buds, Nothing / CMF Buds, ASTRO, PlayStation PULSE Explore (`054C:0ECC`), Sony INZONE, ROCCAT (`1E7D:3A3F`), SteelSeries Arctis &amp; GameBuds, HyperX, Razer BlackShark (`V2`/`V3`) &amp; Barracuda, Logitech (`G435` incl. Jieli `4C4A:4155`, `G735` `046D:0AD8`), JBL Quantum &amp; **Flip 7** (`0057:2107`), Marshall EMBERTON II, Audeze Maxwell / 2, Turtle Beach Gen 3, Alienware AW920H, Jabra GNP, AKG N9 Hybrid, Fractal Scape, Poly BT600, ATK (`N9 Pro/Ultra`, `Mercury`), MCHOSE V9, AULA A7Pro, VGN OMNISOUND, MOONDROP GM01 Pro, ENDORFY Viro, Google Fast Pair (`FE2C`), HeadsetControl 4.3.0 |
| **Controllers &amp; Phones** | Xbox Wireless / Bluetooth, PlayStation DualShock 4 / DualSense / Edge, Valve Steam Controller (`28DE`), Switch Pro (`057E:2009`), 8BitDo (`Ultimate 2/2C`, `Pro 2/3`), BigBigWon Armor X Pro (dongle + BLE), GameSir (`Nova`, `G7 Pro`, `Cyclone 2/Pro`, `Super Nova`, `Tarantula Pro`), Flydigi (`Vader 5 Pro`, `Apex 5`), BEITONG (`KP20`/`KP40D`), Android phones via Microsoft Phone Link, Generic HID |

<details>
  <summary><strong>Known limitations &amp; protocol caveats</strong></summary>

- **Crowded Windows 11 centered taskbars:** Extremely dense taskbar icon rows can approach the strip area; enable **Make room for other taskbar widgets** under Appearance when pairing with third-party bars.
- **Sleeping devices:** Inactive mice/keyboards may ignore queries until moved; their last valid percentage remains visible and dimmed (`graceSec` 30-minute default).
- **Microsoft Phone Link:** Reads local Windows 11 `StartMenuCompanion.json` cache (on any Windows display language); readings older than 3 hours appear dimmed.
- **Logitech `046D:C542` (C-U0019):** Exposes no HID++ battery queries (same constraint as Solaar).
- **Keychron keyboards:** Stock firmware exposes battery over Bluetooth only; 2.4 GHz requires the [QMK firmware patch](docs/keychron_keyboard_firmware/README.md).
- **GameSir Cyclone Pro (`3537:1015`):** Pair once over Windows BLE so Taskbar Vitals can poll service `0x8650` while playing on the 2.4 GHz dongle ([details](docs/gamesir_cyclone_pro.md)).
- **Single-client RFCOMM / COM links:** Only one app can hold Sony RFCOMM or ATK N9 serial COM ports at a time. If the official phone app or ATK HUB holds the link, Taskbar Vitals skips cleanly until free.
- **AirPods 1% AAP L2CAP:** Requires a Windows L2CAP bridge driver (`NTPodsAAP`, `PodPilotAap`, or `MagicAAP`); without one, Taskbar Vitals falls back to 10%-step BLE proximity ads.

</details>

---

## Installation, SmartScreen &amp; Update Verification

| Package | Best For | Notes |
|---|---|---|
| **Setup Installer** (`TaskbarVitals-Setup-2.3.1.exe`) | Daily desktop use | Pick **Install for me only** (no admin rights) or **All users**. Includes Start menu shortcut &amp; uninstaller. |
| **Portable ZIP** (`TaskbarVitals-2.3.1-portable.zip`) | USB drives / custom folders | Extract and launch `TaskbarVitals.exe`. Bundled with `TaskbarVitalsTemp.exe` &amp; `headsetcontrol.exe`. |
| **winget / Scoop Templates** | Package managers | Manifests live under [`installer/packaging/`](installer/packaging/README.md). |

- **Seamless Legacy Migration:** Installing over an existing `WirelessBattery` or `BatteryHub` setup keeps all device aliases, alert thresholds, startup settings, 30-day battery logs, and 365-day health records intact.
- **Windows SmartScreen:** Releases are open-source binaries without a commercial Authenticode signature, so SmartScreen may show *"Windows protected your PC"*. Click **More info → Run anyway** and optionally verify against [`SHA256SUMS.txt`](https://github.com/symNistaken/TaskbarVitals/releases/latest).
- **ECDSA P-256 Offline Updater Verification:** Stable builds check GitHub Releases anonymously after startup and every 24 hours. Before running any update, `TaskbarVitals.exe` verifies `SHA256SUMS.txt.sig` offline against the embedded ECDSA P-256 public key (`src/update_public_key.h`) via Windows BCrypt and verifies the setup binary hash under an exclusive lock. Zero device or user telemetry ever leaves your PC.
- **Network connections:** The app only connects out in these cases, and never sends device readings, usage data, or account details:
  - *Update check* (official stable builds only): `api.github.com`, about 30 seconds after startup and then at most once every 24 hours. It sends a normal HTTPS request, so GitHub sees your IP address and the app version in the user agent. Turn it off with **Automatically check for updates** in **Settings → General**. An update is only downloaded (from `github.com` hosts) after you click **Download and install**.
  - *Speed test*: `speed.cloudflare.com`, only when you click **Run speed test** (Control Center or quick menu). It downloads about 10 MB and uploads 2 MB of filler data. Cloudflare sees your IP address. Never clicking it means it never connects.

---

## CLI &amp; Local JSON Pipe

Run any option from PowerShell or Command Prompt (output stays in English for issue reports):

| Flag | Behavior |
|---|---|
| `TaskbarVitals.exe --list` | Print detected peripherals and battery levels, then exit. |
| `TaskbarVitals.exe --json` | Print peripheral readings as a structured JSON array, then exit. |
| `TaskbarVitals.exe --text` | Print a concise single-line summary for YASB / Rainmeter. |
| `TaskbarVitals.exe --dump` | Dump HID collections, USB devices, Bluetooth links &amp; AAP diagnostics to `%TEMP%`. |
| `TaskbarVitals.exe --events` | Monitor wireless receiver HID push-wake events for 60 seconds. |
| `TaskbarVitals.exe --report` | Open **Request support for a device** prefilled with your hardware IDs. |
| `TaskbarVitals.exe --demo` | Display synthetic multi-brand devices for layout testing (touches no history). |
| `TaskbarVitals.exe --trace` | Write per-poll timing traces to `%TEMP%\wirelessbattery-trace.log`. |
| `TaskbarVitals.exe --quit` | Request a running Taskbar Vitals instance to exit cleanly. |

Enable **Local JSON pipe (`\\.\pipe\TaskbarVitals`)** under **Settings → General** for Stream Deck, Rainmeter, or automation scripts (ACL restricted to your user SID, remote clients rejected):

```powershell
$pipe = [System.IO.Pipes.NamedPipeClientStream]::new('.', 'TaskbarVitals', [System.IO.Pipes.PipeDirection]::In)
$pipe.Connect(1000)
$reader = [System.IO.StreamReader]::new($pipe)
$snapshot = $reader.ReadToEnd() | ConvertFrom-Json
$reader.Dispose(); $pipe.Dispose()
$snapshot.devices
$snapshot.system
```

---

## Building from Source

### Windows (MSYS2 MINGW64 / Command Prompt)

Uses **C++17 + Win32** (`pacman -S mingw-w64-x86_64-gcc make` in MSYS2 **MINGW64**, or `g++` + `windres` on `PATH` with `build.bat`):

| Goal | Command |
|---|---|
| Build app &amp; temp helper | `make -j12` (MSYS2) or `build.bat 2.3.1 stable` (cmd) |
| Versioned test build | `make -j12 VERSION=2.3.1 CHANNEL=test` |
| Run full C++ test suite | `make test VERSION=2.3.1 CHANNEL=test` |
| Package Setup &amp; Portable ZIP | `powershell -NoProfile -ExecutionPolicy Bypass -File installer\build-installer.ps1 -Version 2.3.1` *(requires [Inno Setup 6](https://jrsoftware.org/isinfo.php))* |

### Linux (Experimental)

Reuses core read-only HID drivers over `hidraw` with a **GTK4 / StatusNotifierItem** tray widget (`linux/`, `src/linux/`, `src/linux_paths.h`):

```sh
# Fedora: sudo dnf install gcc-c++ make gtk4-devel cairo-devel
# Ubuntu: sudo apt install g++ make libgtk-4-dev libcairo2-dev
./build-linux.sh
./taskbar-vitals --list
./build-linux.sh test

# Grant read-only hidraw access (remove any legacy 70/99-wireless-battery.rules first)
sudo cp linux/70-taskbar-vitals.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules && sudo udevadm trigger
```

---

## Localization &amp; Contributing

Taskbar Vitals ships **21 built-in languages**: `English`, `العربية`, `Deutsch`, `Español`, `فارسی`, `Français`, `עברית`, `Magyar`, `Italiano`, `日本語`, `한국어`, `Polski`, `Português (Brasil)`, `Русский`, `Svenska`, `ภาษาไทย`, `Türkçe`, `Українська`, `Tiếng Việt`, `简体中文`, `繁體中文` (all 20 translations updated for 2.2.0).

> **Help wanted.** If you speak one of these languages and spot a rough phrase in [`lang/`](lang/), corrections are very welcome as a pull request or an [issue](https://github.com/symNistaken/TaskbarVitals/issues). The same goes for bugs and devices that show a wrong or missing battery level: open an issue and attach the output of `TaskbarVitals.exe --report`.

- **Customize locally:** Open **Settings → General → Language → Add your own language...** to copy `_template.txt` in `%APPDATA%\WirelessBattery\lang\` to `<code>.txt`.
- **Contribute:** See [`CONTRIBUTING.md`](CONTRIBUTING.md) for driver architecture, test registration, and security rules, and [`SECURITY.md`](SECURITY.md) for vulnerability disclosure &amp; signing notes.

---

## Support the Project

Taskbar Vitals is free, open-source, and ad-free:

- **Star the repository** on GitHub so more Windows hardware enthusiasts can find it.
- **Request or verify hardware** via `TaskbarVitals.exe --report` or [Issue Templates](https://github.com/symNistaken/TaskbarVitals/issues/new/choose).
- **Buy Me a Coffee:** Support test hardware purchases and releases at **[buymeacoffee.com/symnistaken](https://buymeacoffee.com/symnistaken)** (also linked under **Settings → General → Support the project...**).

---

## Credits &amp; License

- **Bundled / Integrated Open-Source Tools:** [HeadsetControl](https://github.com/Sapd/HeadsetControl) (GPL-3.0, headset fallback) and [PawnIO](https://pawnio.eu) `IntelMSR` + `AMDFamily17` modules (LGPL-2.1+, read-only CPU package temperature).
- **Project Heritage:** Built under **GPL-3.0-or-later** atop the public [BatteryHub](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor) codebase by `krisgfx9` and community contributors, along with open-source protocol research credited across driver headers.

Licensed under the **[GNU General Public License v3.0 or later](LICENSE)**.
