#
# SPDX-FileCopyrightText: 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#
# The Echo Dot with Clock (5th gen) is the Echo Dot (5th gen)'s board with a
# 5x21 LED clock display behind the fabric: the same MT8519, MT7663 Wi-Fi and
# Bluetooth, amplifier, microphones, light ring, buttons and UBI layout, and
# the kernel source Amazon releases for both. So it builds from the Dot's
# device tree (device/amazon/cannoli) with its own stock boot image, whose
# three board device trees describe the clock display, its own Wi-Fi power
# tables and the clock daemon in device/amazon/cheesecake.
#

# The Wi-Fi blobs and stock boot image in vendor/amazon/cheesecake
# (scripts/extract-cheesecake-blobs.sh) in place of the Dot's.
CANNOLI_BLOBS := cheesecake

# Nothing on the Echo can accept the adb key prompt.
WITH_ADB_INSECURE := true

# No system ringtones or UI sounds.
TARGET_EXCLUDE_SYSTEM_SOUNDS := true

# Inherit from those products. Most specific first.
$(call inherit-product, $(SRC_TARGET_DIR)/product/generic_no_telephony.mk)

# The Echo Dot (5th gen)'s device tree.
$(call inherit-product, device/amazon/cannoli/device.mk)

# Inherit some common LineageOS stuff.
$(call inherit-product, vendor/lineage/config/common_mini_tablet_wifionly.mk)

# Kiosk Satellite's custom ROM contract in place of ro.biscuit.ota (dot.mk).
ECHO_ROM_MANIFEST := true

# Inherit the Kiosk Satellite Edition layer.
$(call inherit-product, vendor/kiosk-satellite/config/common.mk)
$(call inherit-product, device/kiosk-satellite/cheesecake/device.mk)

PRODUCT_NAME := lineage_cheesecake
PRODUCT_DEVICE := cheesecake
PRODUCT_MANUFACTURER := Amzn
PRODUCT_BRAND := google
# (KS) marks the Kiosk Satellite Edition image wherever Android shows the
# manufacturer and model, such as in Home Assistant.
PRODUCT_MODEL := Echo Dot with Clock 5th Gen (KS)
PRODUCT_CHARACTERISTICS := tablet,nosdcard

# One locale keeps every APK's resources small.
PRODUCT_LOCALES := en_US
