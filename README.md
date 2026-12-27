<h1 align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/banners/ks_banner_dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="assets/banners/ks_banner_light.svg" />
    <img alt="Kiosk Satellite for Home Assistant" src="assets/banners/ks_banner_default.svg" width="650" />
  </picture>
</h1>

<p align="center">
<a href="https://github.com/meiser79/lineageos-echo-kiosk-satellite/releases?q=cheesecake"><img src="https://img.shields.io/badge/dynamic/regex?url=https%3A%2F%2Fraw.githubusercontent.com%2Fmeiser79%2Flineageos-echo-kiosk-satellite%2Fmain%2FCHANGELOG-cheesecake.md&search=%23%23%20%28%5Cd%7B4%7D%5C.%5Cd%2B%5C.%5Cd%2B%29%20-&replace=%241&label=Cheesecake&style=for-the-badge&cacheSeconds=3600&color=18bcf2" alt="Echo Dot with Clock (5th gen) release"></a>
<a href="https://github.com/meiser79/lineageos-echo-kiosk-satellite/releases?q=rook"><img src="https://img.shields.io/badge/dynamic/regex?url=https%3A%2F%2Fraw.githubusercontent.com%2Fmeiser79%2Flineageos-echo-kiosk-satellite%2Fmain%2FCHANGELOG-rook.md&search=%23%23%20%28%5Cd%7B4%7D%5C.%5Cd%2B%5C.%5Cd%2B%29%20-&replace=%241&label=Rook&style=for-the-badge&cacheSeconds=3600&color=18bcf2" alt="Echo Spot (1st gen) release"></a>
</p>

<p align="center">
<a href="https://ko-fi.com/meiser79"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white" alt="Support me on Ko-fi"></a>
</p>

<p align="center">
<a href="https://kiosksatellite.com">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/jxlarrea/kiosk-satellite/main/assets/badges/works-with-kiosk-satellite-dark.svg">
    <img alt="Works with Kiosk Satellite" src="https://raw.githubusercontent.com/jxlarrea/kiosk-satellite/main/assets/badges/works-with-kiosk-satellite.svg" height="56">
  </picture>
</a>
</p>

LineageOS 18.1 (Android 11) images for the Amazon Echo Dot with Clock (5th gen) and the Amazon Echo Spot (1st gen), tuned to run [Kiosk Satellite](https://github.com/jxlarrea/kiosk-satellite) for Home Assistant. The Dot runs it without a screen, as a voice satellite, intercom and speaker, and shows the time on its clock display. The Spot runs the full Kiosk Satellite experience on its round screen. Both describe themselves to Kiosk Satellite as a [custom ROM](https://kiosksatellite.com/docs/custom-roms/).

The images build on the Kiosk Satellite Edition layer of [jxlarrea/lineageos-echo-kiosk-satellite](https://github.com/jxlarrea/lineageos-echo-kiosk-satellite). The Dot's uses the device tree of the Echo Dot (5th gen) from there. The Spot's uses [R0rt1z2](https://github.com/R0rt1z2)'s LineageOS 18.1 port in [amazon-oss](https://github.com/amazon-oss).

<div align="center">

| Device | Codename | Model |
| --- | --- | --- |
| [Echo Dot with Clock (5th gen)](docs/echo-dot-with-clock.md) | `cheesecake` | C4E8S3 |
| [Echo Spot (1st gen)](docs/echo-spot.md) | `rook` | VN94DQ |

</div>

Each image leaves out what Kiosk Satellite never uses on that device, installs Kiosk Satellite on its first boot with every permission it needs and installs new releases of the image from this repository. The device's guide, linked in the table, lists everything its image does. The other Echos have their images in [jxlarrea/lineageos-echo-kiosk-satellite](https://github.com/jxlarrea/lineageos-echo-kiosk-satellite).

## Installing

1. **Unlock the device and install TWRP.** See Unlocking for the [Echo Dot with Clock (5th gen)](docs/unlocking.md#echo-dot-with-clock-5th-gen) or the [Echo Spot (1st gen)](docs/unlocking.md#echo-spot-1st-gen). [Getting into TWRP](docs/twrp.md) covers starting TWRP and checking its version. The Dot with Clock follows the steps of the [Echo Dot (5th gen)](docs/twrp.md#echo-dot-5th-gen) there.
2. **Install the image** with the steps in the guide for the [Echo Dot with Clock (5th gen)](docs/echo-dot-with-clock.md#installing) or the [Echo Spot (1st gen)](docs/echo-spot.md).

The images come from the [releases](https://github.com/meiser79/lineageos-echo-kiosk-satellite/releases). Each release is for one device, with the device and version in its title and the codename in its tag, such as **Echo Spot (1st gen) 2026.12.6** tagged `rook-2026.12.6`. Releases for the Echo Dot with Clock (5th gen) have tags that start with `cheesecake-`.

## Updating

Once a device runs its image, it installs new releases over the air. Home Assistant shows a new release on the device's **Firmware** update entity. Kiosk Satellite shows it in its remote admin. The device's guide covers the details. A device on a network without Internet access can [update from your own server](docs/offline-updates.md).

## Building

See [Building](docs/building.md). `make cheesecake` builds the image for the Echo Dot with Clock (5th gen) and `make rook` the one for the Echo Spot (1st gen), both in Docker.

## Thank you for your support

Thank you to everyone who supports my work through [Ko-fi](https://ko-fi.com/meiser79).

<p align="center">
<a href="https://ko-fi.com/meiser79"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white" alt="Support me on Ko-fi"></a>
</p

## Credits

- [R0rt1z2](https://github.com/R0rt1z2), for the LineageOS 18.1 port for the MT8163 Echos in [amazon-oss](https://github.com/amazon-oss) that the MT8163 images build on, the Echo Show 5 (2nd gen) and the Echo Show 8 (1st gen) included. Also for amonet on the Echo, the Echo Dot and the Echo Shows with its TWRP and for the saiyaku unlock and TWRP on the Echo Show 8 (2nd gen).
- [hkfuertes](https://github.com/hkfuertes), for the [CM14.1 port](https://github.com/hkfuertes/amazon_device_biscuit) of the Echo Dot. BiscuitService, the light ring daemon, the audio route and the light sensor HAL came from it.
- [meiser79](https://github.com/meiser79), who brought the Echo Dot up on LineageOS 18.1 first. [Their port](https://github.com/meiser79/android_device_amazon_biscuit) guided the Echo Dot image.
- xyz and k4y0z for amonet and its first Echo Dot port. k4y0z also made `fastbrick` with R0rt1z2.
- [bboe](https://github.com/bboe) for [firebreak](https://github.com/bboe/firebreak).
- [Gamer92000](https://github.com/Gamer92000), who extended firebreak in [gamer-firebreak](https://github.com/Gamer92000/gamer-firebreak) to unlock the Echo Dot (5th gen) and the Echo Dot with Clock (5th gen).
- [graetzu](https://github.com/graetzu), whose [techo5-cheesecake](https://github.com/graetzu/techo5-cheesecake) the clock display's pixel layout and font follow.

[Credits](docs/credits.md) records what each one's work brought to this repository.

## License

This repository's own code and docs are licensed under the [Apache License 2.0](LICENSE). A patch in `patches/` stays under the license of the project it changes, such as GPL-2.0 for the kernel patches. Amazon's firmware that some patches carry remains Amazon's.

[Kiosk Satellite](https://github.com/jxlarrea/kiosk-satellite), the application the images run, is not part of this repository and has its own license, [CC BY-NC-ND 4.0](https://github.com/jxlarrea/kiosk-satellite/blob/main/LICENSE). The images download its official release during setup.
