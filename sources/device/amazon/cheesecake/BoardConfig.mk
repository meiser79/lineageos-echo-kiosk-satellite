#
# SPDX-FileCopyrightText: 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#
# The Echo Dot with Clock (5th gen) uses the Echo Dot (5th gen)'s board
# settings, kernel configuration included: Amazon's MT8519 kernel builds the
# clock display's LED drivers (aw210xx, lp50xx, is31fl3246) for both. The boot
# image takes the board device trees from vendor/amazon/cheesecake's stock
# boot image (bootimg.mk). DEVICE_PATH stays the Dot's tree, which holds every
# file these settings name.
#

include device/amazon/cannoli/BoardConfig.mk

TARGET_BOOTLOADER_BOARD_NAME := cheesecake
