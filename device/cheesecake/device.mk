#
# SPDX-FileCopyrightText: 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#
# What only the Echo Dot with Clock (5th gen) gets on top of the Echo Dot (5th
# gen)'s device tree in sources/device/amazon/cannoli, its own files in
# sources/device/amazon/cheesecake and the layer the Echo Dots share
# (vendor/kiosk-satellite/config/dot.mk). stage-tree.sh copies
# device/cheesecake/ to device/kiosk-satellite/cheesecake in the tree. The
# Echo Dot (5th gen)'s own layer is not in the tree when this builds, so what
# it sets is repeated here.
#

$(call inherit-product, vendor/kiosk-satellite/config/dot.mk)

LOCAL_PATH := device/kiosk-satellite/cheesecake

# The clock display and the service Kiosk Satellite sets its marks and text
# through (device/amazon/cheesecake/clock).
PRODUCT_SOONG_NAMESPACES += \
    device/amazon/cheesecake
PRODUCT_PACKAGES += \
    cheesecake-clockd \
    CheesecakeClockService

# The speaker output never goes to standby, as on the Echo Dot (5th gen).
# Every standby closes the playback PCM, shutting down GASRC2, ETDM2_OUT and
# the amplifier, so the next sound after 3 seconds of silence crackled while
# the converter and amplifier started back up. Bluetooth outputs still idle
# after the usual 3 seconds (patches/cannoli/frameworks/av).
PRODUCT_PROPERTY_OVERRIDES += \
    ro.audio.flinger_standbytime_ms=4294967295

# System updates download to a RAM staging folder (/mnt/vendor/biscuit-ota,
# empty at rest) while keeping status files on /cache/biscuit-ota. Slot B holds
# TWRP and system_b is merged into the single-slot UBI pool, so updates flash
# slot A directly from RAM without touching slot B, as on the Echo Dot (5th
# gen).
PRODUCT_PROPERTY_OVERRIDES += \
    ro.biscuit.ota.dir=/mnt/vendor/biscuit-ota \
    ro.biscuit.ota.state_dir=/cache/biscuit-ota \
    ro.biscuit.ota.in_ram=1 \
    ro.biscuit.ota.single_slot=1 \
    ro.storage.compressed_userdata=1

# System updates from this repository's releases, which have the Echo Dot with
# Clock (5th gen)'s images and are signed with the key in
# common/dot/ota/release-key.pem. The upstream repository has no cheesecake
# releases. A value set with setprop stays, since the persistent properties in
# /data load after this default. No ?per_page=100: the build splits a property
# at every = and drops the value.
PRODUCT_SYSTEM_DEFAULT_PROPERTIES += \
    persist.biscuit.ota.releases=https://api.github.com/repos/meiser79/lineageos-echo-kiosk-satellite/releases

# Kiosk Satellite's custom ROM manifest (kiosksatellite.com/docs/custom-roms):
# the image's name, device, version and repository for Settings > About > System, the
# Dot's hardware (no screen, no battery, the microphone capture and the Echo
# Dot (5th gen)'s 22 dB base gain, whose microphones and audio HAL it shares),
# the buttons, the system updates through BiscuitService's RomUpdateService
# and the settings Kiosk Satellite sets on the Echo Dot images.
# lineage_cheesecake.mk sets ECHO_ROM_MANIFEST, so dot.mk leaves
# ro.biscuit.ota out and Kiosk Satellite reads this instead.
PRODUCT_COPY_FILES += \
    device/kiosk-satellite/cheesecake/rom.json:$(TARGET_COPY_OUT_SYSTEM)/etc/kiosk-satellite/rom.json
