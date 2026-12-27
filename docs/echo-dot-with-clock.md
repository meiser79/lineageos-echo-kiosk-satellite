# Echo Dot with Clock (5th gen)

A LineageOS 18.1 (Android 11) image for the 5th generation Echo Dot with Clock (`cheesecake`, model `C4E8S3`), tuned to run [Kiosk Satellite](https://github.com/jxlarrea/kiosk-satellite) as a voice satellite, intercom and speaker for Home Assistant.

The Echo Dot with Clock is the [Echo Dot (5th gen)](echo-dot-5th-gen.md)'s board with a 5x21 LED clock display behind the fabric: the same MT8519, MT7663 Wi-Fi and Bluetooth, amplifier, microphones, light ring, buttons and NAND layout. Its image builds from the Echo Dot (5th gen)'s device tree and kernel, so everything in the [Echo Dot (5th gen) guide](echo-dot-5th-gen.md) applies to it too. This page covers where the two differ.

> [!CAUTION]
> The image is only for the Echo Dot with Clock (5th gen), model C4E8S3, codename `cheesecake`. The Echo Dot (5th gen) without a clock, model C2N6L4, has [its own image](echo-dot-5th-gen.md). Check the model number on the bottom of the Dot before you open it.

## What differs from the Echo Dot (5th gen)

- **The clock display shows the time.** See [Clock display](#clock-display).
- **Its own board device trees.** The boot image keeps Fire OS's three signed Echo Dot with Clock device trees (HVT, EVT, DVT and PVT), which describe the clock display's LED drivers. U-Boot turns on the chips the board has, as it does for the light ring.
- **Its own Wi-Fi power limits.** The Wi-Fi firmware's transmit power table and regulatory database come from this Dot's own Fire OS.
- **A custom ROM for Kiosk Satellite.** The image tells Kiosk Satellite its name, version, updater and microphone gain through Kiosk Satellite's [custom ROM](https://kiosksatellite.com/docs/custom-roms/) manifest. See [How Kiosk Satellite knows the Dot](#how-kiosk-satellite-knows-the-dot).
- **Its own releases.** BiscuitService installs releases tagged `cheesecake-` and never an Echo Dot (5th gen) release.

Android reports the Dot as an **Echo Dot with Clock 5th Gen (KS)**.

## Before you start

- **An unlocked Dot with TWRP in slot B.** [Gamer92000](https://github.com/Gamer92000)'s [gamer-firebreak](https://github.com/Gamer92000/gamer-firebreak) unlocks the Echo Dot with Clock with `uv run firebreak unlock --device cheesecake` from a checkout of the repository, and installs headless TWRP 3.7.0_9-0 in slot B, as for the Echo Dot (5th gen). [Its guide](https://github.com/Gamer92000/gamer-firebreak/blob/main/docs/cheesecake.md) covers the USB pads, which sit where the Echo Dot (5th gen) has them, and each step. See [Unlocking](unlocking.md#echo-dot-with-clock-5th-gen).
- **adb on your computer and the soldered USB connection**, as in the [Echo Dot (5th gen) guide](echo-dot-5th-gen.md#before-you-start).

## Installing

Follow [Installing](echo-dot-5th-gen.md#installing) in the Echo Dot (5th gen) guide with the `.zip` file of the newest [Echo Dot with Clock (5th gen) release](https://github.com/meiser79/lineageos-echo-kiosk-satellite/releases?q=cheesecake), the release titled **Echo Dot with Clock (5th gen)** with the highest version. Its installer stops with `This package is for cheesecake` on any other device. Then follow [After installing](echo-dot-5th-gen.md#after-installing).

## Updating

As on the [Echo Dot (5th gen)](echo-dot-5th-gen.md#updating): BiscuitService finds new releases in this repository and installs them in RAM, and Home Assistant shows them on the Dot's **Firmware** entity. To take releases from another place, set **ROM update feed URL** in Kiosk Satellite's **Settings > Device > Updates** or `persist.biscuit.ota.custom_url`, as [Updates from your own server](offline-updates.md) describes.

The `/cache` problem the Echo Dot (5th gen) guide describes for its releases `2026.12.1` to `2026.12.3` does not affect this Dot's releases. They have the fix from the first one, `2026.12.1`.

## Clock display

`cheesecake-clockd` shows the time as `HH:MM` with a blinking colon. It shows dashes until the Dot has the time from the network. The time zone is Android's (`persist.sys.timezone`). With the brightness on automatic, the display dims with the room's light from the TSL2540 light sensor.

| Property | Default | What it does |
| --- | --- | --- |
| `persist.cheesecake.clock` | `1` | `0` turns the display off. |
| `persist.cheesecake.clock_24h` | `1` | `0` shows a 12-hour clock. |
| `persist.cheesecake.clock_brightness` | `0` | `1` to `255` sets a fixed brightness, `0` follows the room's light. |

They take effect within a second, for example:

```sh
adb shell setprop persist.cheesecake.clock_24h 0
adb shell setprop persist.cheesecake.clock_brightness 40
```

### Timers and alarms

Android on the Dot does not know about the timers and alarms Kiosk Satellite and Home Assistant run. The [Echo Dot Clock](https://github.com/meiser79/kiosk-satellite-echo-dot-clock) plugin for Kiosk Satellite 2026.12.41 or later lights the Timer and Alarm marks from them and can count a timer down in place of the time.

The plugin binds to the image's `me.jxl.cheesecake.clock/.ClockDisplayService` and calls its [`IClockDisplay`](../sources/device/amazon/cheesecake/clock/service/src/me/jxl/cheesecake/clock/IClockDisplay.aidl):

| Call | What it does |
| --- | --- |
| `show(token, timer, alarm, text)` | Turns the Timer and Alarm marks on or off and shows the text in place of the time. Text longer than the display scrolls. New text as wide as the old keeps its place, so a countdown runs on while it scrolls. Letters, digits and `: . , - + ! ? / % = ( ) < >` are shown, `*` as a degree sign. Empty text gives the time back. Returns `false` when `cheesecake-clockd` is not running. |
| `clear(token)` | Takes back what the token set. |

A change shows at once. A mark is on while any token says so, and the latest token's text shows. What a token set also goes when the app behind it stops or crashes, so nothing stays on the display.

The service only takes calls from the device owner, which is Kiosk Satellite on this image, and from system and root. Any other app gets a `SecurityException`. The service passes the calls on to `cheesecake-clockd` through `/dev/socket/cheesecake-clockd`, which apps cannot open.

## How Kiosk Satellite knows the Dot

The image describes itself to Kiosk Satellite 2026.12.41 or later as a [custom ROM](https://kiosksatellite.com/docs/custom-roms/), with `/system/etc/kiosk-satellite/rom.json` (`device/cheesecake/rom.json` in this repository):

- **The image.** Kiosk Satellite's **About > System** names it LineageOS 18.1 Kiosk Satellite Edition, with its version and build date, and links to this repository and this guide. Kiosk Satellite 2026.12.42 or later also shows Echo Dot with Clock (5th gen) as the **Device model**.
- **System updates** go through BiscuitService's `me.jxl.kiosk.rom.IRomUpdateService`, the custom ROM update interface, instead of the other Echo Dots' own. The image has no `ro.biscuit.ota`, which would have Kiosk Satellite take the Echo Dots' path, with the upstream repository's name and link. **ROM update feed URL** stays in `persist.biscuit.ota.custom_url` and goes before `persist.biscuit.ota.releases`. Clear it to go back to this repository's releases.
- **22 dB of microphone base gain** under **Microphone gain**, as on the Echo Dot (5th gen), whose microphones and audio driver layer this Dot shares. 0 dB is then the Dot's right level. Kiosk Satellite sets **Microphone gain** back to 0 dB once when it first sees the base gain.
- **The Dot's real Wi-Fi address for ESPHome** on a fresh install, as on every Echo Dot image.
- **The microphone settings every Echo image pins:** the raw `MIC` capture, its format on automatic and Kiosk Satellite's own echo canceller, hidden from the settings.

The light ring and the buttons work as on the other Echo Dots.

## Everything else

[Settings](echo-dot-5th-gen.md#settings), [Device commands](echo-dot-5th-gen.md#device-commands) and [What the image leaves out](echo-dot-5th-gen.md#what-the-image-leaves-out) are the Echo Dot (5th gen)'s. [Getting into TWRP](twrp.md#echo-dot-5th-gen) works the same on this Dot.
