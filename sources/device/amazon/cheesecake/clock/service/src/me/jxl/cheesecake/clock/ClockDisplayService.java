/*
 * SPDX-FileCopyrightText: 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

package me.jxl.cheesecake.clock;

import android.app.Service;
import android.app.admin.DevicePolicyManager;
import android.content.Intent;
import android.net.LocalSocket;
import android.net.LocalSocketAddress;
import android.os.Binder;
import android.os.IBinder;
import android.os.Process;
import android.os.RemoteException;
import android.util.ArrayMap;
import android.util.Slog;

import java.io.IOException;
import java.nio.charset.StandardCharsets;

/**
 * Lets Kiosk Satellite set the Timer and Alarm marks and text on the clock
 * display, through IClockDisplay. cheesecake-clockd's socket is only for the
 * system, and Binder says which app is calling, so no other app gets to the
 * display. It runs inside system_server, as BiscuitService does, so it costs no
 * process of its own, and only exists while something is bound to it.
 *
 * Each token has its own connection to the daemon, which drops what a
 * connection set when it closes. So nothing stays on the display when the app
 * behind a token dies or system_server restarts.
 */
public final class ClockDisplayService extends Service {
    private static final String TAG = "ClockDisplayService";
    private static final String SOCKET = "cheesecake-clockd";
    // The daemon drops a client whose line is longer than 256 bytes.
    private static final int MAX_TEXT = 200;
    // A daemon that hangs must not hold up system_server's Binder threads.
    private static final int TIMEOUT_MS = 1000;

    private final class Client implements IBinder.DeathRecipient {
        final IBinder token;
        LocalSocket socket;

        Client(IBinder token) {
            this.token = token;
        }

        @Override
        public void binderDied() {
            drop(token);
        }

        void send(byte[] lines) throws IOException {
            if (socket != null) {
                try {
                    socket.getOutputStream().write(lines);
                    return;
                } catch (IOException e) {
                    // The daemon restarted: connect to the new one.
                    disconnect();
                }
            }
            socket = new LocalSocket();
            try {
                socket.connect(new LocalSocketAddress(SOCKET, LocalSocketAddress.Namespace.RESERVED));
                socket.setSoTimeout(TIMEOUT_MS);
                socket.getOutputStream().write(lines);
            } catch (IOException e) {
                disconnect();
                throw e;
            }
        }

        void disconnect() {
            if (socket == null) return;
            try {
                socket.close();
            } catch (IOException ignored) { }
            socket = null;
        }
    }

    // Guarded by itself.
    private final ArrayMap<IBinder, Client> mClients = new ArrayMap<>();

    private final IClockDisplay.Stub mBinder = new IClockDisplay.Stub() {
        @Override
        public boolean show(IBinder token, boolean timer, boolean alarm, String text)
                throws RemoteException {
            enforceCaller();
            if (token == null) throw new IllegalArgumentException("missing token");
            byte[] lines = ("timer " + (timer ? 1 : 0) + "\nalarm " + (alarm ? 1 : 0)
                    + "\ntext " + clean(text) + "\n").getBytes(StandardCharsets.US_ASCII);
            synchronized (mClients) {
                Client client = mClients.get(token);
                if (client == null) {
                    client = new Client(token);
                    token.linkToDeath(client, 0);
                    mClients.put(token, client);
                }
                try {
                    client.send(lines);
                    return true;
                } catch (IOException e) {
                    Slog.w(TAG, "no connection to " + SOCKET + ": " + e.getMessage());
                    return false;
                }
            }
        }

        @Override
        public void clear(IBinder token) {
            enforceCaller();
            if (token != null) drop(token);
        }
    };

    @Override
    public IBinder onBind(Intent intent) {
        return mBinder;
    }

    // The last binding is gone, and the service with it. Not on this thread,
    // system_server's main one, which must not wait for a call that waits for
    // the daemon.
    @Override
    public void onDestroy() {
        new Thread(() -> {
            synchronized (mClients) {
                while (!mClients.isEmpty()) drop(mClients.keyAt(0));
            }
        }, "ClockDisplayClear").start();
        super.onDestroy();
    }

    private void drop(IBinder token) {
        synchronized (mClients) {
            Client client = mClients.remove(token);
            if (client == null) return;
            token.unlinkToDeath(client, 0);
            client.disconnect();
        }
    }

    // Kiosk Satellite is the device owner on this image, as for
    // BiscuitService's installSystemUpdate.
    private void enforceCaller() {
        final int uid = Binder.getCallingUid();
        if (uid == Process.ROOT_UID || uid == Process.SYSTEM_UID) return;
        final long identity = Binder.clearCallingIdentity();
        try {
            DevicePolicyManager dpm = getSystemService(DevicePolicyManager.class);
            String[] packages = getPackageManager().getPackagesForUid(uid);
            if (dpm != null && packages != null) {
                for (String pkg : packages) {
                    if (dpm.isDeviceOwnerApp(pkg)) return;
                }
            }
        } finally {
            Binder.restoreCallingIdentity(identity);
        }
        throw new SecurityException("only the device owner may use the clock display");
    }

    // The daemon's font is ASCII, and a line break would start a new command.
    private static String clean(String text) {
        if (text == null) return "";
        StringBuilder out = new StringBuilder();
        for (int i = 0; i < text.length() && i < MAX_TEXT; i++) {
            char c = text.charAt(i);
            out.append(c >= ' ' && c <= '~' ? c : ' ');
        }
        return out.toString();
    }
}
