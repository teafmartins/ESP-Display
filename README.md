# ESP Display – Universal Remote Display Firmware

**ESP Display** is a custom firmware developed for the Waveshare ESP32-S3 Touch LCD 5", transforming the device into a standalone graphical display remotely controlled through a REST API.

## Main features

- **Remote content display:** Receive PNG, JPEG, RGB565, simplified HTML and plain text through HTTP POST requests.
- **Advanced graphics:** Image resizing, PNG transparency, anti-aliased fonts and native QR code generation.
- **Image library:** Store and reuse images directly within HTML layouts.
- **Content expiration:** Individual display duration defined in each HTTP request.
- **Web administration:** Password-protected management interface.
- **API security:** Configurable authentication token.
- **Network configuration:** Wi-Fi, DHCP, static IP, gateway and DNS.
- **Time synchronization:** Configurable NTP servers and time zones.
- **System monitoring:** CPU, temperature, RAM, PSRAM, storage and network information.
- **Logging and diagnostics:** Remote log management, statistics and maintenance tools.
- **Advanced LCD settings:** Configurable pixel clock and display buffer parameters.
- **Standby management:** Custom standby image, black screen or backlight off.
- **Remote screenshot:** View the current screen content.
- **Configuration backup and restore.**
- **OTA firmware updates.**

All firmware and configuration data are stored in internal flash memory, with no SD card required.

## Purpose

To provide a **universal, standalone and remotely managed display solution**, easily integrated with industrial systems, ERP applications, logistics platforms, production monitoring and other business applications, without embedding business logic in the device itself.

---

# ESP Display v0.2.4 — stability and PNG transparency

- Advanced Display Settings under Network / Display / Time: pixel clock 12/16/18/21 MHz, bounce buffers 10/20/30 lines, optional DMA restart at next VSYNC after each presentation, image background color. Save and reboot. Defaults: 16 MHz and 20 lines, single framebuffer. If allocation fails the driver retries with 16 MHz and 10 lines. Status reports effective settings. This does not implement double buffering or guarantee flicker elimination.
- PNG alpha compositing: RGBA, grayscale+alpha, indexed tRNS and RGB/grayscale color key transparency, subject to existing PNG decoder limits. HTML images blend with existing rendered content; standalone images blend with configured background. Browser image preview and RAW conversion use configured background.
- Test `test/transparent.png` by POST or upload it as a local asset and send `test/transparency.html`.
- Existing DIO settings, partitions and authentication unchanged. C++ firmware and hardware testing required.

# ESP Display v0.2.3 — image and font update

- Backoffice accepts PNG/JPG/JPEG, previews Fit / Fill / Stretch, and normalizes images to 1024 × 600 PNG in the browser. Browser-supported progressive JPEG and interlaced PNG can therefore be displayed without decoding those formats on the ESP. RAW remains unchanged. The backoffice also offers a Send as RGB565 checkbox to bypass the PNG decoder for live display.
- Direct API accepts `image/jpeg` (baseline JPEG, maximum 4096 px per dimension and 12 MP), or PNG (non-interlaced, up to 1024 px wide and 4096 px high, up to 8 bits per channel). Encoded request limit remains 3 MiB. PNG scanline limits are retained for decoder safety. Larger or unsupported images should be normalized using the backoffice or sender. JPEG EXIF rotation is not applied on direct API uploads. PNG alpha is flattened against white in the decoder. Backoffice transparency is flattened against black.
- `X-Display-Fit: contain` (default), `cover`, or `stretch` for direct image POSTs. Standby images uploaded in the backoffice are already fitted; direct standby uploads are shown with contain on reload.
- HTML `<img>` accepts PNG/JPEG via base64, local files (.png/.jpg/.jpeg) or the existing allowlisted HTTP host. Existing 512 KiB per asset and 64 KiB HTML limits apply. HTML image sizes use stretch, as before.
- Proportional, antialiased raster glyphs derived from Noto Sans, regular and bold, with Latin-1 accents and common punctuation. HTML supports font-size 8–144 px and font-weight bold/600+. This is a fixed font family, not a browser font engine. Raster glyphs are scaled; no external font files are needed. See licenses/.
- No changes to partition layout, DIO configuration, API authentication or saved configuration.
- Build: `python tools/build_release.py`. Install OTA binary using authenticated backoffice. Source-only release: C++ build and hardware testing still required.

## New test commands (PowerShell)

```powershell
curl.exe --noproxy "*" -X POST "http://192.168.1.125/display" -H "X-Auth-Token: YOUR_TOKEN" -H "Content-Type: image/jpeg" -H "X-Display-Fit: contain" --data-binary "@test/photo.jpg"
curl.exe --noproxy "*" -X POST "http://192.168.1.125/display" -H "X-Auth-Token: YOUR_TOKEN" -H "Content-Type: text/html" --data-binary "@test/fonts.html"
```

The original reference below describes the inherited features. Where image or font limits differ, this release note takes precedence.

---

# ESP Display v0.2.3 — English edition

Waveshare ESP32-S3-Touch-LCD-5, 1024 × 600, Rev 1.2. Experimental source code; not compiled or hardware-tested in this environment. Based on the v0.1.1 DIO firmware that booted on the device. LCD/CH422G settings and partition layout are unchanged. No SD card or precompiled binaries are included. This edition translates the UI, LCD messages and examples without changing firmware behavior, API or configuration keys.

## Build on Windows

Extract to a new folder. Open PowerShell in `ESP-Display` (containing `platformio.ini`).

```powershell
python -m platformio --version
python tools/build_release.py
```

If dependencies are missing:

```powershell
python -m pip install platformio "esptool>=4.8,<5"
```

Successful builds produce `release/ESP-Display-Full.bin`, `release/ESP-Display-OTA.bin` and `release/SHA256SUMS.txt`. The included GitHub Actions workflow also builds and publishes binaries as artifacts.

## Upgrade without losing configuration

If you can sign in to the existing v0.2.3 backoffice, open Maintenance, select Firmware OTA and upload `ESP-Display-OTA.bin`. Since v0.2.1, `/firmware` requires an administrator session and CSRF token, not just the API token.

If locked out of v0.2.1, use USB: Flash Download Tool (ESP32-S3, `ESP-Display-Full.bin` at `0x0`, DoNotChgBin, DIO preserved, correct COM port, 115200/460800), or:

```powershell
python -m esptool --chip esp32s3 --port COM3 --baud 460800 write_flash 0x0 release/ESP-Display-Full.bin
```

Do not use ERASE, erase_flash, uploadfs or OTA.bin at 0x0. LittleFS starts at 0xa10000, outside the merged binary. Full installation resets the boot application and may affect rollback. Keep the previous binary and check settings after reboot. Use manual BOOT mode if the device is stuck in a boot loop.

Only the old v0.1.1 DIO firmware (reports 0.1.0) accepts API token authentication for OTA:

```powershell
curl.exe --noproxy "*" -X POST "http://192.168.1.125/firmware" -H "X-Auth-Token: YOUR_TOKEN" -H "Content-Type: application/octet-stream" --data-binary "@release/ESP-Display-OTA.bin"
```

## First setup and password migration

Open the web UI. The **Set administrator password** form validates the existing API token on migration, then accepts a new password of 12–128 characters and confirmation. Migration invalidates the legacy v0.2.1 hash once; admin.json stores `user_defined=true` so subsequent boots do not reopen setup. Once setup is complete, the API token cannot reset the administrator password. Existing v0.2.3 credentials remain valid.

On a fresh installation without Wi-Fi, connect to the protected ESP-DISPLAY-xxxxxx access point using the credentials shown on the LCD. Open http://192.168.4.1, enter the AP password as initial proof, set an administrator password, sign in as admin, and configure network and API token under Network. Save and reboot. A recovery AP created when connection fails at boot retains the existing administrator password. No AP is created during a later network outage.

Under Security, view, copy or change the API token after signing in. Changing it requires the administrator password, immediately invalidates the previous token and does not reboot or clear the display. Generate 64 random hexadecimal characters or enter 12–128 printable ASCII characters without spaces. The initial API token on a fresh installation is set under Network. Administrator passwords use salted PBKDF2-HMAC-SHA256. Wi-Fi password and API token remain recoverable by the firmware. HTTP is not encrypted. `data/config.example.json` is an example only; do not uploadfs.

## Web administration

![Network, display and time settings in the ESP Display backoffice](docs/backoffice-network.png)

*Example from ESP Display Administration v0.2.2.*

- Dashboard: device status, RAM/PSRAM, Flash/LittleFS, Wi-Fi, CPU, internal chip temperature, uptime, reset reason, NTP, image/TTL, counters, BMP framebuffer screenshot and device identification (flash backlight for 5 seconds).
- Network / Display / Time: edit network, initial token, standby mode, overlays, backlight schedule, NTP, POSIX time zone, syslog and logging. Saving reboots. Mainland Portugal: `WET0WEST,M3.5.0/1,M10.5.0`. Use an internal NTP server IP if Internet access is unavailable. NTP is a client, not a server. Manual time requires NTP disabled and is not guaranteed after power loss.
- Images: upload PNG/RGB565, HTML/text, manage PNG assets, test TTL, upload standby PNG, restore standby, control backlight.
- Logs: last 100 entries in RAM, clear or disable, optional UDP syslog by IP (unencrypted, delivery not guaranteed).
- Maintenance: reset statistics, clear temporary files, list files, export/import configuration without secrets, OTA, optional SHA-256, reboot, factory reset. Factory reset removes settings and images, not firmware.
- Security: change token and password; single admin session, HttpOnly/SameSite cookie, inactivity expiry, CSRF token for writes, simple login rate limit. Changing password ends the session. Use an isolated internal VLAN; never expose to the Internet. Logs and backups exclude credentials.
- API: built-in reference.

Dashboard polls `/status` every 5 seconds while open, counting as session activity. Backups exclude Wi-Fi password, token and admin hash; importing on a new device requires credentials. Manual rollback requires a valid previous partition; older firmware may lack security controls. Automatic bootloader rollback and firmware signatures are not implemented.

## Image tests

```powershell
curl.exe --noproxy "*" -X POST "http://192.168.1.125/display" -H "Content-Type: image/png" -H "X-Auth-Token: YOUR_TOKEN" -H "X-Display-TTL: 0" -H "X-Display-ID: TEST" --data-binary "@test/teste.png"
```

Or use `@test/barras.png` (simple RGB8). PNG: non-interlaced, 1024×600, 8 bits per sample; RGB, RGBA, grayscale, grayscale+alpha and 8-bit indexed formats accepted by code, subject to PNGdec support. Maximum 3 MiB. A separate decode buffer protects the previous valid image. Errors distinguish header, PNG open/decode/lines, allocation, checksum, write and LCD failures. The previous PNG issue was not reproduced here.

```powershell
curl.exe --noproxy "*" -X POST "http://192.168.1.125/display" -H "Content-Type: application/octet-stream" -H "X-Auth-Token: YOUR_TOKEN" --data-binary "@test/teste.rgb565"
```

RAW RGB565 is exactly 1,228,800 bytes, little-endian, top-to-bottom rows, no header. Active images stay in PSRAM, not Flash, and are not restored after reboot. BMP screenshot reflects the logical framebuffer, not physical backlight status.

### Display headers

| Header | Value / rule |
|---|---|
| `X-Auth-Token` | API token for external clients |
| `Content-Type` | `image/png`, `application/octet-stream` (RAW), `text/html`, `text/plain` |
| `X-Display-TTL` | 0 or omitted: unlimited; 1–604800 seconds: expire to standby; monotonic time since successful display |
| `X-Display-ID` | Optional ID, up to 128 bytes, shown in status |
| `X-Display-Sequence` | Optional uint64, must exceed last accepted sequence since boot; reset in maintenance; unsequenced requests remain allowed |
| `X-Display-Wakeup` | 1: turn on backlight, override schedule while active; 0: do not wake; omitted: use wake_on_post and respect schedule |
| `X-Display-Checksum` | Optional hexadecimal SHA-256 of exact request body |

TTL is per image and independent of NTP. Wi-Fi loss does not clear an active image; expiry returns to standby. TTL is not authorization to load a truck: server must validate QR codes and reject old shipments. Use finite TTL for logistics QR images. Standby mode `standby` shows custom/default image and optional overlays; `black` displays black with backlight on; `off` displays black with backlight off. Schedule requires a valid clock.

## HTTP API

`GET /health` is public (Uptime Kuma); `GET /status` requires token or session. Status JSON groups `device`, `network`, `memory`, `storage`, `display`, `statistics`, `datetime`; older clients may need adaptation.

```powershell
curl.exe --noproxy "*" "http://192.168.1.125/status" -H "X-Auth-Token: YOUR_TOKEN"
curl.exe --noproxy "*" -X POST "http://192.168.1.125/clear" -H "X-Auth-Token: YOUR_TOKEN"
```

Display API (token or administrator session + CSRF): POST `/display`, `/clear`, `/standby`, `/screen/on`, `/screen/off`, `/backlight` (`{"on":true}`).

Administrator (session; CSRF for writes): GET `/config`, `/logs`, `/files`, `/time`, `/network/diagnostics`, `/screenshot`; POST `/config`, `/password`, `/logs/clear`, `/statistics/reset`, `/storage/cleanup`, `/maintenance`, `/time/sync`, `/time/set` (`{"epoch":1796414400}` with NTP disabled), `/identify`, `/sequence/reset`, `/standby/preview`, `/standby/image`, `/startup`, `/offline`, `/firmware`, `/firmware/rollback`, `/reboot`, `/factory-reset`; DELETE `/standby/image`.

`/firmware` accepts OTA.bin with `application/octet-stream` and optional `X-Firmware-SHA256`. Programmatic admin: POST `/login` with `{"user":"admin","password":"..."}`, retain cookie and use returned `X-CSRF-Token` for writes. POST `/logout` ends session. GET `/session` obtains CSRF for active session.

## Experimental static HTML

![Loading dock display with truck registration, loading progress and a validation QR code](docs/html-loading-dock.png)

*Example of an HTML layout sent to the ESP32.*

Not a browser. Local rendering only, no JavaScript, external CSS or arbitrary server access. Coordinates relative to parent in pixels (`left`, `top`, `width`, `height`), preferably explicit. Supported tags: `html`, `body`, `div`, `p`, `span`, `h1/h2/h3`, `b/strong`, `br`, `img`, `progress`, `qrcode`, `table/tr/td/th` (explicit positioning, no table algorithm). Inline CSS: color, solid background (`background` / `background-color`), font size, padding, dimensions, `border-width`, `border-color`; simple percentage dimensions. Bitmap ASCII font, approximate multiples of 12 px; non-ASCII replaced with ?, no external fonts, distinct font weights, flex/grid, full CSS margins, CSS background images or full automatic layout. Avoid overlap. Unsupported tags fail; unknown CSS properties ignored. Use lowercase tags, explicit closing tags except img/br/progress/qrcode, quoted attributes.

Limits: HTML/text 64 KiB, 256 tags, 11 nesting levels. PNG assets: 8-bit non-interlaced, up to 1024×600 and 512 KiB each, subject to PNGdec support. Transparency composited against white, no alpha blending over layout. Base64 counts toward HTML limit. Nearest-neighbor resizing. Native QR: version 6, medium ECC, up to 100 bytes, 4-module quiet zone, minimum 3 pixels/module, must fit on LCD. Use large high-contrast squares; test physical scanners. PNG QR should preserve whole modules without interpolation.

Examples:
- `test/layout.html`: native QR and Base64 logo.
- `test/layout-qr-png.html`: server-generated QR and logo, both Base64.
- `test/layout-assets.html`: local logo; upload `test/logo.png` in library first.
- `test/layout-url.html`: remote logo; authorize server IP under Network and adjust URL. HTTP port 80, PNG with Content-Length, no redirects.
- `test/texto.txt`: plain text.

```powershell
curl.exe --noproxy "*" -X POST "http://192.168.1.125/display" -H "Content-Type: text/html" -H "X-Auth-Token: YOUR_TOKEN" -H "X-Display-TTL: 0" --data-binary "@test/layout.html"
curl.exe --noproxy "*" -X POST "http://192.168.1.125/display" -H "Content-Type: text/html" -H "X-Auth-Token: YOUR_TOKEN" --data-binary "@test/layout-qr-png.html"
curl.exe --noproxy "*" -X POST "http://192.168.1.125/display" -H "Content-Type: text/plain" -H "X-Auth-Token: YOUR_TOKEN" --data-binary "@test/texto.txt"
```

HTML renders into a separate buffer; failure preserves previous image. TTL, ID, sequence, checksum and wakeup rules unchanged. GET `/display/html` returns active HTML/text literally (token or session), empty if inactive. Editor supports sending and viewing it. Disable HTML/text under Network to allow PNG/RAW only. Local assets persist in LittleFS; active HTML does not. External images disabled by default; require authorized IPv4 address, HTTP without redirects and valid Content-Length. PSRAM cache holds one image for 60 seconds; can be cleared manually. URLs are not automatically refreshed; send a new POST. Remote outages may cause rendering failure. Do not point to the ESP32 itself.

Additional API: GET `/setup/admin` (public setup state); POST `/setup/admin` with `{"proof":"...","password":"...","confirm":"..."}` (initial setup only); GET `/token` and POST `/token` with `{"current":"...","token":"...","generate":false}` or `generate:true` (admin, CSRF for writes). GET `/assets` lists; GET/POST/DELETE `/assets?name=logo.png` downloads, uploads (image/png) or deletes (admin, CSRF for writes); POST `/cache/clear` clears cache. API token alone cannot upload persistent assets. Use web UI to test.

Dependency: ricmoo/QRCode 0.0.1, `qrcode_initText` API (https://github.com/ricmoo/QRCode).

## Validation before production

1. Compile, verify size and keep previous binary.
2. Upgrade by USB if locked out of v0.2.1; set password using existing token, confirm network/token and test token change.
3. Test health/status with and without token, login and configuration; check that writes without CSRF are rejected.
4. Send PNG and RAW, verify colors, QR readability and screenshot; invalid PNG must preserve previous image.
5. Test TTL 5, 0 and omitted; standby/black/off, backlight and Wi-Fi loss/reconnection without clearing image.
6. Test local NTP, time changes, logs, cleanup, reboot and configuration persistence.
7. Test native HTML, Base64, local assets, authorized URL, native QR, invalid HTML and cache. Test OTA/rollback on a bench unit, including interrupted transfer and invalid checksum.

## Limitations

C++ compilation and hardware validation remain outstanding. Not implemented: touch-to-reveal IP, Ethernet, PWM brightness (on/off only), JPEG/BMP input, rotation, buzzer, webhook, automatic bootloader rollback, signed firmware, HTTPS, SVG, animated GIF, full browser or alpha compositing over arbitrary backgrounds. BMP is screenshot output only. Network diagnostics show gateway, DNS and NTP resolution, not ICMP ping. UDP syslog is basic. RAM logs are fixed at 100 entries and lost on reboot. Wi-Fi recovery AP is created at boot only. QR readability from a forklift must be tested for distance, glare and dimensions.

## Version history

- v0.2.1: Mbed TLS PBKDF2 compilation fix using `mbedtls_pkcs5_pbkdf2_hmac_ext`, same SHA256, salt, 12000 iterations and hash format; DIO and partition layout retained.
- v0.2.3: initial administrator setup, token management, experimental static HTML/text, native QR, image assets and external image cache.
- v0.2.3 English edition: translation only, same firmware version and API. Original example filenames and QR payloads retained for compatibility.

Technical references: https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-5 ; https://github.com/bitbank2/PNGdec ; https://docs.espressif.com/projects/esp-idf/en/v5.4.2/esp32/api-reference/system/system_time.html
