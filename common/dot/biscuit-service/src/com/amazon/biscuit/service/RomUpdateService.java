/*
 * SPDX-FileCopyrightText: 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package com.amazon.biscuit.service;

import android.app.Service;
import android.content.Intent;
import android.os.Binder;
import android.os.IBinder;
import android.os.SystemProperties;

import me.jxl.kiosk.rom.IRomUpdateService;

import org.json.JSONException;
import org.json.JSONObject;

/**
 * The system updates of IBiscuitService through Kiosk Satellite's custom ROM
 * contract, me.jxl.kiosk.rom.IRomUpdateService. An image that lists it in
 * /system/etc/kiosk-satellite/rom.json and leaves ro.biscuit.ota out has Kiosk
 * Satellite use this in place of IBiscuitService's updates. The other Echo
 * Dots still use IBiscuitService.
 */
public final class RomUpdateService extends Service {
    private final IRomUpdateService.Stub mBinder = new IRomUpdateService.Stub() {
        public String status() {
            SystemUpdate update = SystemUpdate.get(RomUpdateService.this);
            try {
                JSONObject json = new JSONObject(update.status());
                json.put("rebootMode", update.rebootMode());
                json.put("customUrl", update.customUrl());
                return json.toString();
            } catch (JSONException e) {
                return update.status();
            }
        }

        public boolean check() {
            final long identity = Binder.clearCallingIdentity();
            try {
                return SystemUpdate.get(RomUpdateService.this).check();
            } finally {
                Binder.restoreCallingIdentity(identity);
            }
        }

        public boolean install() {
            SystemUpdate update = SystemUpdate.get(RomUpdateService.this);
            if (!update.mayInstall(Binder.getCallingUid())) throw new SecurityException("not the device owner");
            final long identity = Binder.clearCallingIdentity();
            try {
                return update.install();
            } finally {
                Binder.restoreCallingIdentity(identity);
            }
        }

        // The updater reboots by itself: nothing waits for it.
        public boolean completeReboot() {
            return false;
        }

        public boolean setCustomUrl(String url) {
            SystemUpdate update = SystemUpdate.get(RomUpdateService.this);
            if (!update.mayInstall(Binder.getCallingUid())) throw new SecurityException("not the device owner");
            final long identity = Binder.clearCallingIdentity();
            try {
                return update.setCustomUrl(url == null ? "" : url.trim());
            } finally {
                Binder.restoreCallingIdentity(identity);
            }
        }
    };

    @Override
    public IBinder onBind(Intent intent) {
        return mBinder;
    }
}
