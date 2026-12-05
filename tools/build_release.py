"""Build and package initial-install and OTA binaries. Run from any directory."""
from pathlib import Path
import hashlib, os, shutil, subprocess, sys
ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / '.pio/build/waveshare_5b'
OUT = ROOT / 'release'
PIO = shutil.which('pio') or shutil.which('platformio')
subprocess.run(([PIO] if PIO else [sys.executable, '-m', 'platformio']) + ['run', '-e', 'waveshare_5b'], cwd=ROOT, check=True)
# The ESP32-S3 Arduino bootloader starts at 0x0; this project's CSV fixes
# the partition table, OTA data and first app at the offsets below.
core = Path(os.environ.get('PLATFORMIO_CORE_DIR', str(Path.home()/'.platformio')))
boot_app = core / 'packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin'
if not boot_app.is_file():
    candidates = list((core/'packages').glob('framework-arduinoespressif32*/tools/partitions/boot_app0.bin'))
    if len(candidates) != 1:
        raise SystemExit('Cannot uniquely locate boot_app0.bin; check PlatformIO upload command.')
    boot_app = candidates[0]
files = [(0x0, BUILD/'bootloader.bin'), (0x8000, BUILD/'partitions.bin'), (0xe000, boot_app), (0x10000, BUILD/'firmware.bin')]
for i,(offset,path) in enumerate(files):
    if not path.is_file(): raise SystemExit(f'Missing {path}')
    limit = files[i+1][0] if i+1<len(files) else 0x510000
    if offset + path.stat().st_size > limit: raise SystemExit(f'Image too large: {path}')
OUT.mkdir(exist_ok=True)
full = OUT/'ESP-Display-Full.bin'
ota = OUT/'ESP-Display-OTA.bin'
# esptool 4.x is a separate build-time dependency, not part of firmware.
cmd = [sys.executable,'-m','esptool','--chip','esp32s3','merge_bin','-o',str(full),'--flash_mode','dio','--flash_size','16MB']
for offset,path in files: cmd += [hex(offset),str(path)]
subprocess.run(cmd, check=True)
shutil.copyfile(BUILD/'firmware.bin',ota)
(OUT/'SHA256SUMS.txt').write_text(''.join(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n' for p in (full,ota)),encoding='ascii')
print(f'Binaries generated: {OUT}')
