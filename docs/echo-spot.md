# Echo Spot (1st gen)

A LineageOS 18.1 (Android 11) image for the 1st generation Echo Spot (`rook`), tuned to run [Kiosk Satellite](https://github.com/jxlarrea/kiosk-satellite) on its round screen for Home Assistant. It is [R0rt1z2](https://github.com/R0rt1z2)'s LineageOS 18.1 port for the Echo Spot in [amazon-oss](https://github.com/amazon-oss), which brings the screen, camera and Bluetooth, with the Kiosk Satellite Edition layer on top.

To move a Spot from R0rt1z2's own image, see [Moving from R0rt1z2's image](#moving-from-r0rt1z2s-image).

## What the image does

- **A raw microphone for Kiosk Satellite.** Kiosk Satellite hears microphone 0 (or the one `echo_service mic` picks) as captured, with no processing from Amazon's audio HAL or the image, as on the Echo Shows. Its own echo canceller then sees the speaker's echo at a fixed delay. `adb shell setprop persist.vendor.amznaec.enable 1` and a reboot turn on the image's own echo canceller instead, with the Echo Show 5's settings. See [Volume](#volume) for the levels to start from.
- **Kiosk Satellite on first boot.** Once the Spot is on Wi-Fi, the latest Kiosk Satellite release is downloaded, installed, given every permission it needs and made the device owner, so its updates install without a confirmation. Kiosk Satellite then makes itself the home launcher and reports the Spot's real Wi-Fi MAC address to Home Assistant.
- **No on-screen onboarding.** There is no setup wizard and no lock screen. adb works over USB from the first boot, so a computer only has to be allowed on the screen once. Allowed computers do not expire. Android's screen timeout is set to never, so only Kiosk Satellite dims the screen or turns it off.
- **Set up from adb.** `echo_service` joins Wi-Fi, sets the time and time zone from your computer and changes the Spot's settings without touching the screen. See [Device commands](#device-commands).
- **Android's usual button.** Press it briefly to turn the screen on or off. Hold it to open the power menu. See [The button](#the-button).
- **Bluetooth both ways.** Phones can play to the Spot as a Bluetooth speaker. The Spot's audio can also go to Bluetooth headphones and speakers. See [Bluetooth](#bluetooth).
- **System updates.** EchoService finds, downloads and installs new releases of this image. Kiosk Satellite shows them in its remote admin and as a **Firmware** update in Home Assistant.
- **A custom ROM for Kiosk Satellite.** The image tells Kiosk Satellite its name, version, updater and microphone gain through Kiosk Satellite's [custom ROM](https://kiosksatellite.com/docs/custom-roms/) manifest. See [How Kiosk Satellite knows the Spot](#how-kiosk-satellite-knows-the-spot).
- **Steady Wi-Fi.** Android keeps the access point it joined instead of moving between mesh nodes or scanning while connected. It picks one by signal strength, preferring 5 GHz. The image also connects to a network in WPA2/WPA3 transition mode with WPA2, including one that also offers WPA2 with SHA256. `echo_service wifi connect` joins a WPA3-only network with WPA3.

## Before you start

- **An unlocked Spot with TWRP.** Follow [Unlocking the Echo Spot](unlocking.md#echo-spot-1st-gen), then [Getting into TWRP](twrp.md#echo-spot-1st-gen).
- **adb** on your computer and a USB cable that carries data.
- **Your Wi-Fi name and password.**

## Installing

1. Download the `.zip` file of the newest [Echo Spot release](https://github.com/jxlarrea/lineageos-echo-kiosk-satellite/releases?q=rook), the release titled **Echo Spot (1st gen)** with the highest version.
2. Start TWRP:

   ```sh
   adb reboot recovery
   ```

   Run `adb devices -l` until it lists the Spot as `recovery`. Then check the TWRP version:

   ```sh
   adb shell getprop ro.twrp.version
   ```

   See [Getting into TWRP](twrp.md#echo-spot-1st-gen) for the version it should print.

3. Erase the Spot and install the image. Replace `<image>.zip` with the file you downloaded:

   ```sh
   adb shell twrp wipe cache
   adb shell twrp wipe data
   adb push <image>.zip /sdcard/update.zip
   adb shell twrp install /sdcard/update.zip
   ```

   The zip goes to `/sdcard`, the Spot's internal storage, because it is larger than the memory TWRP keeps `/tmp` in. `twrp wipe data` leaves `/sdcard` as it is.

   If the install prints an error or `assert failed`, stop here and do not reboot. TWRP is still running, so nothing is lost yet. Otherwise remove the zip and reboot:

   ```sh
   adb shell rm /sdcard/update.zip
   adb reboot
   ```

4. **Allow your computer.** Once the Spot has booted, Android asks on the screen whether to allow USB debugging. Check **Always allow from this computer** and tap **Allow**. It has booted once this prints `1`:

   ```sh
   adb shell getprop sys.boot_completed
   ```

## After installing

1. **Set the time and time zone** from your computer. Pick the line for your computer:

   ```sh
   # Linux
   adb shell echo_service time sync $(date +%s) $(timedatectl show -p Timezone --value)
   # macOS
   adb shell echo_service time sync $(date +%s) $(readlink /etc/localtime | sed 's#.*zoneinfo/##')
   ```

   On Windows, in PowerShell:

   ```powershell
   adb shell echo_service time sync ([DateTimeOffset]::UtcNow.ToUnixTimeSeconds()) "'$((Get-TimeZone).Id)'"
   ```

   Once the Spot is online, Android keeps the time from the network. [Time](#time) covers using your own NTP server.

2. **Join Wi-Fi.** The second command shows the Spot's IP address:

   ```sh
   adb shell "echo_service wifi connect '<ssid>' '<password>'"
   adb shell echo_service wifi
   ```

   Keep the double quotes around the whole command. Without them, `adb shell` splits a Wi-Fi name or password with spaces into separate words before it reaches the Spot. If the name or password has a `!`, a `$`, a single quote, a backslash or other characters your computer's shell treats specially, run the command from a shell on the Spot instead, as the [Echo Dot guide](echo-dot.md#after-installing) shows for the Dot. Inside the double quotes, bash and zsh read a `!` as a history command and a `$` as a variable, so a name like `FRITZ!Box 7590` fails with `event not found` before it reaches the Spot.

   If your router offers separate 2.4 GHz and 5 GHz networks, join the 5 GHz one. On 2.4 GHz, Bluetooth takes airtime from Wi-Fi and can slow voice audio a lot. See [Bluetooth](#bluetooth).

3. **Wait for Kiosk Satellite.** Once the Spot is on Wi-Fi, Kiosk Satellite is downloaded and installed automatically. Follow the progress with:

   ```sh
   adb logcat -s ks-install
   ```

   It prints `downloading`, `installed Kiosk Satellite`, `Kiosk Satellite is the device owner` and `permissions granted`. This takes a couple of minutes. Kiosk Satellite then opens on the screen.

   If it prints `download failed`, the installer stops and tries again at the next boot, so restart the Spot with `adb reboot`. If the download keeps failing, download the APK from the URL in the `downloading` line on your computer and install it from there. At the next boot the installer makes it the device owner and gives it its permissions:

   ```sh
   adb install <kiosk-satellite>.apk
   adb reboot
   ```

4. **Set up Kiosk Satellite.** Go through its setup wizard on the screen or at `http://<spot ip>:2324` in a browser: an admin password, your Home Assistant connection and the wake word. The Spot's screen is small and round, so the browser is easier. Then add the Spot in Home Assistant under **Settings > Devices & services**, where Home Assistant lists it as discovered.

EchoService names the Spot `echo-spot-ks` and the last three characters of its serial, `echo-spot-ks-62e` for example, so your router lists it under its own name. Android reports it as an **Echo Spot (KS)**.

## Moving from R0rt1z2's image

To move a Spot from R0rt1z2's LineageOS 18.1 image to this one, install it by hand. Step 2 of [Installing](#installing) checks the TWRP version.

1. **Back up Kiosk Satellite**, if it runs on the Spot. In its remote admin, use **Export configuration** and keep the file.
2. **Install the image** with the steps in [Installing](#installing), `twrp wipe data` included.
3. **Set the time, join Wi-Fi and wait for Kiosk Satellite** as in [After installing](#after-installing).
4. **Restore the backup.** In the setup wizard, choose **Restore from configuration file** and pick the file you exported.

Nothing from R0rt1z2's image carries over. GApps, Magisk and anything else it installed through `addon.d` are gone after the install, so there is no need to wipe the system partition first.

## Updating

EchoService installs new releases of this image. Home Assistant shows a new release on the Spot's **Firmware** update entity. Kiosk Satellite shows it under **About > System** in its remote admin and on the Overview. Install it from either place.

EchoService downloads the release and checks it against GitHub's checksum and the release signature. Then it restarts the Spot into TWRP, which installs the release and starts Android again. The Spot has one copy of the system, so this takes it offline for a few minutes, once. Kiosk Satellite and its settings stay.

An update installs only from TWRP 3.7.0_9-0. With any other TWRP it writes nothing and starts Android again, and Home Assistant and Kiosk Satellite show why. Install the release by hand from TWRP then, with the steps in [Installing](#installing), leaving out `twrp wipe data`.

EchoService checks for a new release a minute after every boot. Kiosk Satellite asks it to check again twice a day. The Spot looks for releases in [meiser79/lineageos-echo-kiosk-satellite](https://github.com/meiser79/lineageos-echo-kiosk-satellite/releases), which has the Spot's releases, and installs only releases signed with that repository's key. [Updates from your own server](offline-updates.md) covers a Spot on a network without Internet access. [System updates](#system-updates) covers the same from adb.

If installing an update from Home Assistant or Kiosk Satellite does nothing, check that Kiosk Satellite is the device owner. EchoService only takes an update from the device owner:

```sh
adb shell echo_service status
```

The Kiosk Satellite line must end in `device owner`. Android only makes an app the device owner while the Spot has no accounts, so a Google account, for example from GApps, keeps it from happening. Remove the account and restart the Spot. The [Kiosk Satellite installer](#kiosk-satellite-installer) makes Kiosk Satellite the device owner at the next boot.

## Settings

### Volume

Start with the Spot's master volume at 70% and Kiosk Satellite's media player and assistant volumes at 100%, the levels that work best on the Echo Show 5. If the wake word misses over music, turn the master volume down a step. A fresh install sets these levels: master volume 10 of 15, which Kiosk Satellite shows as 70%, with Kiosk Satellite's own volumes at their defaults.

```sh
adb shell echo_service volume
adb shell echo_service volume music 10
```

To check that all four microphones work:

1. Turn off **Enable Voice Satellite** in Kiosk Satellite's Voice Satellite settings, since Kiosk Satellite holds the microphones while it listens.
2. The test needs `adb root` to open the microphones. Allow it and print the level of each channel over 4 seconds:

   ```sh
   adb shell echo_service adb root on
   adb root
   adb shell echo_mic_test 4
   ```

3. Turn **Enable Voice Satellite** back on and switch root off again:

   ```sh
   adb unroot
   adb shell echo_service adb root off
   ```

Channels 0 to 3 are the microphones and should read within a few dB of each other. Channels 4 and 5 are the speaker and read very low when nothing plays. In a quiet room the test only reads background noise, so talk at a normal volume near the Spot while it runs for a clearer comparison.

Kiosk Satellite hears microphone 0. If microphone 0 reads well below the others, switch Kiosk Satellite to another one with `echo_service mic`. The first command switches to microphone 1. The second goes back:

```sh
adb shell echo_service mic 1
adb shell echo_service mic 0
```

The audio stays raw, only the microphone changes. The switch applies within a second without a restart and stays across restarts and updates. `echo_service mic` shows which microphone Kiosk Satellite hears. `echo_mic_test` always shows the microphones in their own order.

### How Kiosk Satellite knows the Spot

The image describes itself to Kiosk Satellite as a [custom ROM](https://kiosksatellite.com/docs/custom-roms/), with `/system/etc/kiosk-satellite/rom.json` (`device/rook/rom.json` in this repository):

- **The image.** Kiosk Satellite's **About > System** names it LineageOS 18.1 Kiosk Satellite Edition, with its version and build date, and links to this repository and this guide. Kiosk Satellite 2026.12.42 or later also shows Echo Spot (1st gen) as the **Device model**.
- **System updates** go through EchoService's `me.jxl.kiosk.rom.IRomUpdateService`, the custom ROM update interface, instead of the Echo Shows' own. The image has no `ro.echo.ota`, which would have Kiosk Satellite take the Echo Shows' path. In **Settings > Device > Updates**, Kiosk Satellite's **ROM update feed URL** points EchoService at another releases list. It stays in `persist.echo.ota.custom_url` and goes before `persist.echo.ota.releases`. Clear it to go back to this repository's releases.
- **12 dB of microphone base gain** under **Microphone gain**, as on the Echo Show 5, whose microphone path the Spot shares. 0 dB is then the Spot's right level. Kiosk Satellite sets **Microphone gain** back to 0 dB once when it first sees the base gain.
- **Now Playing in the Vertical layout** on a fresh install, for the round screen.
- **The microphone settings every Echo image pins:** the raw `MIC` capture, its format on automatic and Kiosk Satellite's own echo canceller, hidden from the settings.

### The button

The Spot's power button works as on an Android tablet:

- **A short press** turns the screen on and off.
- **Holding it** opens the power menu, to restart the Spot or turn it off.

The Spot has no privacy mode. Unlike the Echo Shows, it has no privacy chip and no light that would show privacy is on, so the button never turns the microphones off. `echo_service privacy`, `privacy on` and `privacy timeout` answer `no privacy button`. To stop Kiosk Satellite listening, turn off its wake word or Voice Satellite.

So that nobody at the Spot can open the power menu, run the first command. Holding the button then does nothing. The second goes back:

```sh
adb shell echo_service button press
adb shell echo_service button menu
```

### Screen

- **The screen timeout is never,** so only Kiosk Satellite dims the screen or turns it off. `echo_service screen timeout <seconds>` sets one.
- **No clock on a sleeping screen.** LineageOS's ambient display is off, so the screen shows nothing while it is off. `echo_service screen ambient on` brings the clock back.
- **No lock screen.** `echo_service lockscreen on` turns the swipe lock screen on.
- **A tap wakes the screen.** The Spot's touch chip keeps sensing while the screen is off, as on Fire OS, so a single tap on the screen turns it back on. The tap does not reach Kiosk Satellite. Android's Double tap to wake setting does nothing on the Spot. Android does not tell Kiosk Satellite what woke the screen, so **Wake to screensaver** counts a tap as **Power button**.

### Bluetooth

Bluetooth is on. Android 11 can either take audio from phones or play to headphones and speakers, not both at once, so EchoService sets the Spot up for one or the other. The last choice stays across reboots. A fresh Spot takes audio from phones.

- **As a Bluetooth speaker.** Make the Spot discoverable for five minutes, then pair your phone with the Spot and accept the pairing on the Spot's screen:

  ```sh
  adb shell echo_service bt pair
  ```

- **With Bluetooth headphones or a speaker.** Put them in pairing mode, then run the command below. EchoService pairs the Spot with the first ones it finds or with the first whose name has the text you give. Then the Spot's audio plays through them. With a name, ones paired before reconnect without pairing mode:

  ```sh
  adb shell echo_service bt connect
  adb shell echo_service bt connect '<name>'
  ```

  Without a name, EchoService takes any headphones or speaker nearby that is in pairing mode, so give a name where neighbors have Bluetooth audio.

Switching between the two restarts Bluetooth, which drops what was connected. `adb logcat -s EchoBluetooth` shows how a `bt connect` went. Kiosk Satellite's Bluetooth proxy for Home Assistant keeps scanning in both.

The Spot's Bluetooth chip holds Bluetooth audio back while a scan window that has a pause after it lasts. Android's balanced scan, the proxy's default, scans for one second every four seconds, which made Bluetooth audio stutter while the proxy ran. A fresh install scans for 30 ms every 120 ms instead, the same share of time in short windows. The proxy's Continuous mode scans without pause and plays cleanly as it is. To change the balanced scan, set its window and interval in milliseconds. A new scan picks them up, so turn the proxy off and on or restart Bluetooth afterward:

```sh
adb shell settings put global ble_scan_balanced_window_ms 30
adb shell settings put global ble_scan_balanced_interval_ms 120
```

> [!WARNING]
> Bluetooth and 2.4 GHz Wi-Fi share one radio on the Spot. With Bluetooth on, Wi-Fi gets less airtime even with nothing paired. On a 2.4 GHz network, pings to the Spot can take much longer and voice audio can reach Home Assistant slower than real time, so speech to text answers late or times out. Join a 5 GHz network or turn Bluetooth off if you do not use the Spot as a speaker, with headphones or as a Bluetooth proxy.

### Time

- **Network time.** Android sets the clock over NTP from `time.android.com` at every boot and once a day after that. To use another NTP server, such as your router or a time server on your network, set its name or IP address:

  ```sh
  adb shell settings put global ntp_server 192.168.1.1
  ```

  Wait a few seconds, then restart the Spot with `adb reboot`. Android saves the setting a moment after it changes, so a restart right away can lose it. Android reads the setting the next time it syncs, so the new server takes over at the restart. Android does not use an NTP server your router hands out over DHCP. To go back to `time.android.com`, run:

  ```sh
  adb shell settings delete global ntp_server
  ```

- **Time zone.** The Spot has no mobile network, so Android cannot find the time zone by itself. [After installing](#after-installing) sets it from your computer. To change it later, run `echo_service time zone` with a zone from the [tz database](https://en.wikipedia.org/wiki/List_of_tz_database_time_zones):

  ```sh
  adb shell echo_service time zone 'America/New_York'
  ```

### Network

- **2.4 GHz after a boot.** Android's first scan after a boot can miss a radio, so Android can join the 2.4 GHz radio of a network that also has 5 GHz. About 30 seconds after the first connection of a boot, EchoService scans once. If the same network has a 5 GHz radio that Android would pick, EchoService reconnects so Android can choose again. Wi-Fi drops for a few seconds when that happens. A network locked to one access point stays where it is.
- **Wi-Fi country.** The Spot has no SIM to learn its country from, and without a country its Wi-Fi driver keeps some channels off. If the Spot does not find your network, for example a 5 GHz network on channel 108, run the first command with your country's two-letter code. The second command shows the country and the third clears it again:

  ```sh
  adb shell echo_service wifi country DE
  adb shell echo_service wifi country
  adb shell echo_service wifi country default
  ```

  Then restart the Spot with `adb reboot`. The country stays through restarts and updates. It also decides which channels the Spot may not use. Most of Europe has no channels 149 to 165, for example, so set the country the Spot is in.

- **WPA3.** `echo_service wifi connect` scans for the network first, which can take up to 15 seconds. It saves a network that only offers WPA3 as WPA3 and any other network as WPA2, including a network in WPA2/WPA3 transition mode. It replaces a saved network of the same name that uses the other kind.
- **Private DNS.** Android keeps its Private DNS setting on Automatic, as LineageOS 18.1 ships it. In this mode Android sends DNS lookups over TLS to any DNS server on the network that supports it and stops using the others. If your router hands out a public DNS server such as 8.8.8.8 next to your local one, every lookup goes to the public server. A name your local DNS server points to a local address, such as your Home Assistant address, then resolves to its public address instead. If a login page or a proxy sits in front of that public address, Kiosk Satellite cannot reach Home Assistant through it and voice answers do not play ([#63](https://github.com/jxlarrea/lineageos-echo-kiosk-satellite/issues/63)). To see which servers Android picked, run:

  ```sh
  adb shell "dumpsys connectivity | grep -o 'ValidatedPrivateDnsAddresses: [^]]*]'"
  ```

  If it prints nothing, no server on the network supports Private DNS and Android uses them all as they are. If it lists a public server, turn Private DNS off with the first command. The Spot then uses the DNS servers your router hands out. The second command turns it back on:

  ```sh
  adb shell settings put global private_dns_mode off
  adb shell settings put global private_dns_mode opportunistic
  ```

- **`.local` names.** A name that ends in `.local`, such as `homeassistant.local`, resolves over mDNS, so Kiosk Satellite can use `http://homeassistant.local:8123` as the Home Assistant address without a DNS record for it ([#79](https://github.com/jxlarrea/lineageos-echo-kiosk-satellite/issues/79)). Android 11 has no such lookup of its own, so the image carries the one Android 13 added. Android asks the devices on the local network for the name and waits up to 2 seconds for an answer. If none comes, the lookup goes to your DNS servers as before, so a `.local` name that only your DNS server knows still resolves, 2 seconds later. Android does not ask over a VPN. To turn the mDNS lookup off, run the first command and restart the Spot. The second command turns it back on, also after a restart:

  ```sh
  adb shell device_config put netd_native mdns_resolution 0
  adb shell device_config put netd_native mdns_resolution 1
  ```

- **adb works over Wi-Fi** on port 5555, as on R0rt1z2's image. A computer still has to be allowed on the Spot's screen once before it can connect. To turn it off, run the first command. The second turns it back on:

  ```sh
  adb shell echo_service adb wifi off
  adb shell echo_service adb wifi on
  ```

- **Allowed computers do not expire.** Android otherwise forgets a computer after 7 days without a connection, which would need a tap on the screen again. `echo_service adb keys expire on` brings the 7 days back.
- **adb root is off,** as LineageOS 18.1 ships it. To use `adb root`, allow it first:

  ```sh
  adb shell echo_service adb root on
  adb root
  ```

  `adb unroot` goes back to a normal shell. `echo_service adb root off` stops `adb root` from working again. A root shell can change anything on the Spot, so turn it off when you are done.

### Amazon's wake word engine

The image does not include Amazon's wake word engine (Pryon) or its wake word models. If you have them, put them in `/data/pryon` on the Spot. pryond, a service in the image, then runs them for Kiosk Satellite, and Kiosk Satellite 2026.11.14 or newer offers **Amazon** as a wake word engine with the wake words and locales you installed. pryond reads this layout:

```
/data/pryon/lib/              Pryon's libraries
/data/pryon/models/<model>/   one model per folder, with its pryon.manifest
/data/pryon/locales.txt       one line per locale: the locale, then its models
```

A line in `locales.txt` looks like `en-US alexa-en-US echo-en-US`. Kiosk Satellite does not offer a model that `locales.txt` leaves out. Some models load `libtvm_modelops_ww_v5_cnet.so` from `/system/lib`. The image links that path to `/data/pryon/lib`, so put that library there with the others.

Amazon's models count "stop" only right after the wake word. So that saying "stop" by itself ends a ringing timer or a reply, pryond loads each model from its own copy in `/data/pryond`. In that copy the stop word counts without the wake word and needs a lower score. pryond never changes your files in `/data/pryon`.

Copying files to `/data/pryon` needs `adb root` (see [Network](#network)). pryond runs as the `nobody` user, so make the files readable to every user:

```sh
adb shell chmod -R a+rX /data/pryon
```

Then check what pryond found:

```sh
adb shell pryond status
```

It prints one line. `"available":true` means Kiosk Satellite can listen with the engine. `missing` names the libraries pryond could not read and `skipped` names the models it cannot use, with the reason. Restart the Spot afterward so Kiosk Satellite sees the change. System updates keep `/data/pryon`. `twrp wipe data` erases it.

### Kiosk Satellite installer

On every boot the image makes sure Kiosk Satellite is installed and has its permissions. To run the Spot without Kiosk Satellite, turn that off:

```sh
adb shell setprop persist.echo.ks_install 0
```

## Device commands

`echo_service` sets up and controls the Spot from `adb shell`. Kiosk Satellite handles most of this once it runs, so these are mainly for setup and troubleshooting. `echo_service` alone prints every command.

```sh
adb shell echo_service status
adb shell "echo_service wifi connect '<ssid>' '<password>'"
adb shell echo_service wifi on|off
adb shell echo_service wifi country ['<code>'|default]
adb shell echo_service bt pair
adb shell echo_service bt connect '<name>'
adb shell echo_service bt on|off
adb shell echo_service time sync '<seconds>' '<zone>'
adb shell echo_service time zone '<zone>'
adb shell echo_service time auto on|off
adb shell echo_service adb wifi on|off
adb shell echo_service adb root on|off
adb shell echo_service adb keys expire on|off
adb shell echo_service mic [<number>]
adb shell echo_service lockscreen on|off
adb shell echo_service button menu|press
adb shell echo_service locale '<tag>'
adb shell echo_service screen on|off
adb shell echo_service screen brightness '<0..255>'|auto
adb shell echo_service screen timeout '<seconds>'|never
adb shell echo_service screen stay-awake on|off
adb shell echo_service screen ambient on|off
adb shell echo_service volume '<stream>' '<level>'
adb shell echo_service hostname '<name>'
adb shell echo_service ks status|install|update|restart
adb shell echo_service logs
```

`echo_service logs` packs the Spot's logs into one file to attach to an issue and prints the `adb pull` command that copies it to your computer. Run `adb root` first to include the kernel's messages.

### System updates

```sh
adb shell echo_service update status
adb shell echo_service update check
adb shell echo_service update install
```

`update status` prints the installed release, the newest one and what the update is doing. `update check` asks GitHub for a newer release right away.

`update install` downloads the newest release to `/data` and checks it against GitHub's checksum and the release signature. Then it restarts the Spot into TWRP, which installs the release and starts Android again. Kiosk Satellite and its settings stay. If the install fails while TWRP writes the system, TWRP stays on screen instead of starting a system that may not boot. Install the release by hand from there with the steps in [Installing](#installing), leaving out `twrp wipe data`.

If an install fails, `update status` says why. TWRP's side of the install is in `/data/system/echo-ota/twrp.log`.

## What the image leaves out

The image is a debloated LineageOS installation, which leaves more free memory for Kiosk Satellite.

Bloat removed:

- **Phone features:** telephony, contacts and the Bluetooth profiles for phone books, messages, file transfer and tethering.
- **Apps a kiosk does not use:** calendar, contacts, the clock, music, the gallery, the calculator, the browser, the camera app, the recorder, the LineageOS updater, AudioFX, printing, backup and the wallet.
- **Background services:** the notification assistant, autofill, system tracing and the metrics, incident, storage statistics and credential services.
