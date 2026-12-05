![Remote Flash logo](readme_logo.png)

# Remote Flash

Based on [Akiyamka/remote-usb](https://github.com/Akiyamka/remote-usb) by Akiyamka. Thank you to the original author and contributors for creating Remote USB.

Turn a LILYGO T-Dongle S3 into a microSD-backed USB drive managed over Wi-Fi. Upload files from a browser, then switch to USB mode to expose them to the connected device.

![The web interface](docs/web_ui_http_mode.png)

## Build, flash, and test

This guide is for the LILYGO T-Dongle S3 and the firmware in `C:\DELRemoteUSB\firmware`. The project has been built on Windows with ESP-IDF 5.5.6. It provides a web file manager, microSD storage, USB mass-storage mode, and an optional unofficial TailTiny Tailscale-compatible client. Remote access through Tailscale has **not yet been confirmed working** on this device; registration alone does not prove remote access works.

The Windows setup below is the configuration previously built successfully on this PC. The Linux container workflow is described near the end of this guide.

## 1. Hardware and software

You need:

- A LILYGO T-Dongle S3 with its USB-A connector and a microSD card formatted with FAT/FAT32. Back up any files on the card first.
- A Windows PC with an available USB data port, a 2.4 GHz Wi-Fi network, and internet access for installation and dependencies.
- ESP-IDF **5.5.6** with the ESP32-S3 toolchain. Install it with the [Espressif Installation Manager](https://docs.espressif.com/projects/idf-im-ui/en/latest/) and select version 5.5.6. It supplies the required Python environment, compiler, CMake, Ninja, and related tools. Follow the installer's prompts for any missing prerequisites.
- This complete firmware folder, including `components/tailtiny`, its nested `components/tailtiny/components/wireguard_lwip` source, `components/wireguard_lwip`, and `web_dist`. The TailTiny checkout in this project is a nested Git repository with a project-specific top-level build file; a plain upstream `remote-usb` download alone does not contain this integration. Preserve the complete existing folder when moving or backing up the project. ESP-IDF's component manager downloads the other dependencies on the first build.
- Optional for remote testing: a Tailscale account and the [Tailscale application](https://tailscale.com/download) on your PC or phone.

The installer creates an ESP-IDF PowerShell shortcut. Alternatively, on this PC, open PowerShell and run:

```powershell
. C:\Espressif\tools\Microsoft.v5.5.6.PowerShell_profile.ps1
```

This path is specific to this installation; use the shortcut if your installation is elsewhere. In the ESP-IDF PowerShell window, check the version and enter the project folder:

```powershell
idf.py --version
cd C:\DELRemoteUSB\firmware
```

The version should report ESP-IDF 5.5.6. Run all following `idf.py` commands in that window. Docker, Node.js, and a web frontend build are not required to build the supplied `web_dist` assets.

## 2. Configure Tailscale (optional)

For local Wi-Fi and USB operation you can leave the auth key blank. To attempt Tailscale connectivity:

1. Sign in to the [Tailscale admin console](https://login.tailscale.com/admin/settings/keys) and generate an auth key. Choose a non-ephemeral key; select pre-approval if your tailnet requires it. A reusable key can be useful if the device must register again, but protect it carefully.
2. In ESP-IDF PowerShell, run `idf.py menuconfig`.
3. Open **TailTiny Configuration → Credentials**, enter the Tailscale auth key, and optionally set the device name. Save and exit. Do not paste the key into chat.
4. For this project, **TailTiny Configuration → Priority peer VPN IP** is set to `100.64.190.38`, the previously supplied PC address. Change it to the accessing PC's Tailscale IPv4 address (`tailscale ip -4` on that PC), or clear it if you do not want a priority peer. This setting is not proof that connectivity will work.

The auth key is stored in the local `sdkconfig` and compiled into the firmware image. Treat `sdkconfig`, `sdkconfig.old`, firmware binaries, and build artifacts as secrets; do not commit or share them. Device keys and credentials are also stored in device flash and are not protected from physical extraction by this guide. `sdkconfig.defaults` does not override values already present in an existing `sdkconfig`; use menuconfig to change active settings.

## 3. Build

From the firmware folder in the activated ESP-IDF PowerShell:

```powershell
idf.py build
```

Wait for `Project build complete`. The build creates `build\remote_usb.bin` and packs the supplied `web_dist` files into `build\webfs.bin`. The project targets `esp32s3` in `sdkconfig.defaults`. Avoid running `idf.py set-target` unnecessarily on an existing setup because it regenerates configuration; review and re-enter any needed settings if you do.

If dependencies are not installed, the first build may need an internet connection. If `idf.py` is not recognized, open the ESP-IDF PowerShell shortcut or activate the profile shown above.

## 4. Flash

1. Insert the microSD card into the dongle. If flashing fails or no serial port is visible, unplug the dongle, hold its **BOOT** button, plug it into the PC while holding the button, and release after it is connected. This puts it in download mode.
2. In Device Manager, expand **Ports (COM & LPT)** and note the USB serial/JTAG COM port. The number can change. You can also list available serial ports with:

   ```powershell
   python -m serial.tools.list_ports -v
   ```

3. Replace `COM7` below with the port you found:

   ```powershell
   idf.py -p COM7 flash
   ```

   A normal `flash` writes the bootloader, partition table, firmware, and `webfs` image. It does not normally erase NVS, but keep a backup of important data and do **not** run `erase-flash` for routine updates: it removes stored Wi-Fi credentials and Tailscale identity.

4. When flashing completes, unplug and reconnect the dongle **without holding BOOT**. The project uses `no_reset` after flashing, so power cycling starts the firmware normally.

## 5. Set or change Wi-Fi

The firmware supports **one** Wi-Fi network at a time. If no credentials are saved, it creates a `wifi.cfg` template on the microSD and exposes the card as a USB drive. To change an existing network, switch to USB mode in the web UI if accessible, or remove the microSD safely and use a card reader.

In the root of the microSD, create a plain-text file named exactly `wifi.cfg`:

```text
ssid=Your2.4GHzNetwork
password=YourWifiPassword
```

Use the real values without quotation marks. Keep exactly one `ssid=` and one `password=` line; the password must be 8–63 characters, or empty for an open network. In Notepad choose **All Files** when saving to avoid `wifi.cfg.txt`. Safely eject the drive, then power-cycle the dongle normally. After a successful connection, the firmware saves the credentials in device NVS and deletes `wifi.cfg`; if connection fails, it enters USB mode and keeps the file so you can correct it. The file contains a plaintext password until deleted.

## 6. Test local HTTP and microSD

1. Connect the PC or phone to the same network as the dongle. Read the dongle's IP from its screen or router's connected-device list.
2. Open `http://<dongle-local-ip>/` in a browser. The file manager should load.
3. Open `http://<dongle-local-ip>/api/status`. Confirm `wifi.connected` and `sd.present` are `true`, and `mode` is `http`.
4. Upload a small disposable test file through the web page, verify it appears, download it and compare its contents, then delete it.

If the web page does not load, confirm the correct IP, 2.4 GHz network, a strong Wi-Fi signal, and that the card is present. A network that isolates wireless clients can prevent local access.

## 7. Test USB mass-storage switching

1. In the web UI, switch to **USB mode**. Windows should detect a removable drive containing the microSD. HTTP file operations cannot use the card while USB owns it.
2. Copy a small disposable file to the drive and verify it. Safely eject the removable drive in Windows.
3. Use the web UI to switch back to **HTTP mode**. Confirm the file appears in the file manager, then delete it if desired. If the interface reports that the host is still using the drive, wait and retry after safely ejecting.

Never remove the card or disconnect during a write. The card must have only one owner at a time; use the mode controls rather than accessing it from both sides simultaneously.

## 8. Test Tailscale separately

1. On the local network, open `/api/status` again. With a key configured, look for `vpn.configured: true`, then wait for `vpn.connected: true` and a `100.x.x.x` VPN IP. The device should appear in the Tailscale admin console. This verifies registration, **not** end-to-end HTTP access.
2. Connect the PC to the same tailnet and check that tailnet access rules allow the PC to reach the dongle on TCP port 80. Try:

   ```powershell
   curl.exe -v --connect-timeout 10 http://<dongle-100.x-ip>/api/status
   ```

3. If that succeeds, open `http://<dongle-100.x-ip>/` in the browser and repeat the small upload/download test. Test again from a different network if you need to verify off-site access.

Remote HTTP and peer connectivity were still being diagnosed when this guide was written. If the device registers but the request times out, verify the access rules, peer address, Wi-Fi signal, tailnet size and serial logs. The configured priority peer is a troubleshooting measure, not a guaranteed fix. A failed `tailscale ping` alone does not identify the root cause. Tailscale protects traffic between tailnet peers, but the existing local HTTP file manager has no login and can be accessed by reachable devices on the local network.

## 9. Serial logs and recovery

When a COM port is available, run (replace `COM7`):

```powershell
idf.py -p COM7 monitor --no-reset
```

Exit with **Ctrl+]**. Do not include auth keys, Wi-Fi passwords, or other secrets when sharing logs. The port may disappear when the firmware changes its USB mode; BOOT mode can make it available for flashing again, but BOOT mode runs the downloader and does not show normal application logs. If no COM port appears, check Device Manager and try another USB data port or a data-capable extension. Avoid erasing flash as a first troubleshooting step.

When capturing startup logs, use a serial connection available during normal application operation; if the native USB port disappears, an external compatible 3.3 V USB-to-serial adapter connected to the board's UART may be needed. Consult the [LILYGO T-Dongle S3 documentation](https://wiki.lilygo.cc/products/t-dongle-series/t-dongle-s3/) for its UART pins and wiring before connecting one.

## Linux: Docker or Podman

The repository provides `firmware/tools/idf`, a wrapper for the official ESP-IDF container. Install Docker or Podman, then from the repository root run:

```sh
cd firmware
./tools/idf build
./tools/idf -p /dev/ttyACM0 flash
./tools/idf -p /dev/ttyACM0 monitor --no-reset
```

Replace `/dev/ttyACM0` with the actual serial device. The wrapper uses the ESP-IDF `release-v5.3` image by default. The modified TailTiny firmware has been built on Windows with ESP-IDF 5.5.6; the current Linux container workflow has not been verified for this integration. The image can be selected with `ESP_IDF_IMAGE`, and the runtime with `IDF_CONTAINER_RUNTIME`. The wrapper caches downloads under `~/.cache/esp-idf-podman/`.

For automated firmware work, follow the repository's `AGENTS.md` instruction to use the wrapper. The native Windows steps above document the previously successful build on this PC.

## Project layout and web assets

```text
firmware/
├── main/                  Startup and application wiring
├── components/            Wi-Fi, storage, USB, HTTP, UI and VPN components
├── web_dist/              Compressed web UI assets
├── partitions.csv         Factory application and web filesystem layout
├── sdkconfig.defaults     Default ESP-IDF settings
└── tools/idf              Linux Docker/Podman wrapper
```

The `web_dist` files are packed into a 1 MiB LittleFS `webfs` partition on each build. To change the web UI, update the precompressed assets, rebuild and flash; keep the partition table and flash capacity consistent. The board uses USB Full-Speed, so large file transfers can take several minutes.
