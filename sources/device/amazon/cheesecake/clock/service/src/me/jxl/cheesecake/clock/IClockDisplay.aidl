// SPDX-FileCopyrightText: 2026 The LineageOS Project
// SPDX-License-Identifier: Apache-2.0

package me.jxl.cheesecake.clock;

// What Kiosk Satellite shows on the clock display. Only the device owner,
// system and root may call it, others get a SecurityException.
//
// The Echo Dot Clock plugin calls these by transaction number, without this
// file: keep the order, and add new methods at the end.
interface IClockDisplay {
    // Set the Timer and Alarm marks and the text in place of the time, empty
    // for the time. They stay until the next call with the same token, clear,
    // the token's death or the last unbind. False when cheesecake-clockd is
    // not running.
    boolean show(IBinder token, boolean timer, boolean alarm, String text);
    // Take back what was set with the token.
    void clear(IBinder token);
}
