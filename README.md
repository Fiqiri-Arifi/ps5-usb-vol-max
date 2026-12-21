# ps5-usb-vol-max

A tiny, firmware-agnostic PlayStation 5 payload that fixes quiet USB headsets and UAC1 USB DACs by raising FreeBSD's `/dev/mixer*` hardware playback channels from their `75%` default to `100%` (`0.00 dB`).

> **Latest release:** [v1.0.0](https://github.com/Fiqiri-Arifi/ps5-usb-vol-max/releases/tag/v1.0.0)

## Why USB headsets and DACs are so quiet on PS5

When a USB Audio Class (UAC1) headset or DAC attaches to a PS5:

1. The PS5's FreeBSD `snd_uaudio` driver exposes the device's hardware Feature Unit as `/dev/mixer0` (up to `/dev/mixer7`) and initializes its playback channels (`vol` and `pcm`) to **`75:75`**.
2. On a typical USB dongle whose hardware Feature Unit spans `-64.00 dB` to `0.00 dB`, `75%` locks the hardware DAC at **~`-16 dB`** before audio even leaves the chip.
3. The PS5 audio daemon writes microphone gain (`SOUND_MIXER_WRITE_MIC`), but never raises `vol` or `pcm` above `75%`. Instead, the PS5 Control Center headphone slider only scales audio digitally in software (`0.0`–`1.0`) on top of that `-16 dB` hardware cut.
4. Windows sets the same UAC Feature Unit directly to `100%` (`0.00 dB`), which is why the exact same USB headset or dongle sounds dramatically louder on PC than on PS5.

## What this payload does

- Scans `/dev/mixer0` through `/dev/mixer7`.
- Uses standard FreeBSD OSS ioctls (`SOUND_MIXER_READ_DEVMASK`, `SOUND_MIXER_WRITE_VOLUME`, `SOUND_MIXER_WRITE_PCM`) to set supported playback channels to `100:100` (`0.00 dB`, native hardware unity gain with zero digital clipping).
- Displays a PS5 system notification confirming the change (for example, `USB Headset Volume: 100% (was 75%)`).
- Exits immediately—no resident background process, no kernel patches, and no firmware-specific offsets.

Because FreeBSD resets `/dev/mixer*` to `75:75` after a reboot or USB replug, run the payload again whenever you reconnect the dongle or reboot (or add it to your autoloader if you want it automatic).

## Compatibility & Testing

- **Firmware support:** Firmware-agnostic (uses only standard `/dev/mixer*` OSS ioctls and `sceKernelSendNotificationRequest`).
- **Tested on hardware:** PS5 firmware `13.60` with a Kingston HyperX 2.4 GHz USB wireless dongle (`VID 0x0951`, `PID 0x1713`, hardware UAC range `-64.00 dB` to `0.00 dB`).
  - Measured before: `vol=75:75`, `pcm=75:75`
  - Measured after: `vol=100:100`, `pcm=100:100` (~`+16 dB` hardware volume restored, matching Windows at 100%, PS5 toast confirmed via Payload Manager).
- Should help any USB headset, wireless dongle, or UAC1 USB-C DAC/dongle whose volume is abnormally low on PS5.

## Usage

### Option 1: Payload Manager (`pldmgr`)
Upload `usb_vol_max.elf` via Payload Manager's web UI or place it under `/data/pldmgr/payloads/local/usb-vol-max/` and launch it whenever your USB headset/DAC is plugged in.

### Option 2: `elfldr` (network)
Send `usb_vol_max.elf` to your console's `elfldr` port (default `9021`), for example with `socat` or `nc`:

```bash
nc -q 0 <PS5_IP> 9021 < usb_vol_max.elf
```

### Option 3: `ps5_autoloader`
Drop `usb_vol_max.elf` into your autoloader directory and add it to `autoload.txt` if you keep your USB dongle plugged in at boot.

## Building from source

Requires John Törnblom's [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk):

```bash
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
make
```

## License

Licensed under the **GNU General Public License v3.0 or later** ([LICENSE](LICENSE)), matching `ps5-payload-sdk`.

PlayStation and PS5 are registered trademarks of Sony Interactive Entertainment Inc. This project is an independent open-source utility and is not affiliated with Sony.
