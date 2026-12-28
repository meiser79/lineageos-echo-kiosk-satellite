/*
 * SPDX-FileCopyrightText: 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package me.jxl.echo.service;

import android.app.Service;
import android.content.Intent;
import android.os.Binder;
import android.os.IBinder;
import android.os.SystemProperties;

import me.jxl.kiosk.rom.IRomUpdateService;

import org.json.JSONException;
import org.json.JSONObject;

/**
 * The system updates of IEchoService through Kiosk Satellite's custom ROM
 * contract, me.jxl.kiosk.rom.IRomUpdateService. An image that lists it in
 * /system/etc/kiosk-satellite/rom.json and leaves ro.echo.ota out has Kiosk
 * Satellite use this in place of IEchoService. The Echo Shows still use
 * IEchoService.
 */
public class RomUpdateService extends Service {
    private final IRomUpdateService.Stub mBinder = new IRomUpdateService.Stub() {
        public String status() {
            SystemUpdate update = SystemUpdate.get(RomUpdateService.this);
            try {
                JSONObject json = new JSONObject(update.status());
                // TWRP installs the update and starts the new system itself.
                json.put("rebootMode", "single");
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

        // No A/B slots: nothing waits for a reboot.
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
