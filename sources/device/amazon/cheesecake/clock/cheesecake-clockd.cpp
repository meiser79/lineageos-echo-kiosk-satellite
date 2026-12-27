/*
 * SPDX-FileCopyrightText: 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Shows the time on the Echo Dot with Clock (5th gen)'s 5x21 LED display.
 *
 * The display is three LED driver chips on i2c@10019100, AW21036, LP5036 or
 * IS31FL3246 depending on the board, each with 36 channels. Amazon's kernel
 * exposes them through its led_class_frame driver as
 * /sys/class/leds/<chip>:frame_0..2: "frame" takes one hex byte per channel,
 * "brightness" the global level. The board device tree maps the channels so
 * that, across the three frames, slot 1 + column * 5 + row lights the dot in
 * that column and row (slot 0 is not connected) and slots 106 and 107 light the
 * Timer and Alarm marks, as in Fire OS's LEDSegmentConfig.json.
 *
 * The pixel layout, the digit shapes and the text font follow graetzu's
 * clockmatrix for TECHO5 (https://github.com/graetzu/techo5-cheesecake, MIT).
 *
 * Properties:
 *   persist.cheesecake.clock             0 turns the display off (default 1)
 *   persist.cheesecake.clock_24h         0 shows a 12-hour clock (default 1)
 *   persist.cheesecake.clock_brightness  1-255, or 0 to follow the room's light
 *                                        through the TSL2540 (default 0)
 *
 * Socket /dev/socket/cheesecake-clockd, which init creates for the system only,
 * takes lines:
 *   timer 0|1     the Timer mark
 *   alarm 0|1     the Alarm mark
 *   text <text>   text shown in place of the time, scrolled if longer than
 *                 the display; "text" alone clears it. New text as wide as
 *                 the old keeps its place, so a countdown runs on while it
 *                 scrolls
 * A mark is lit while any client says so. The latest client's text shows.
 * What a client set goes when it disconnects. The daemon answers nothing.
 *
 * The client is ClockDisplayService (service/), which takes calls from Kiosk
 * Satellite over Binder, checks who calls and holds one connection for each
 * token, so nothing stays on the display when the app that set it stops or
 * dies. Kiosk Satellite's Echo Dot Clock plugin calls it with the kiosk's
 * timers and alarms: Android on the Dot does not know about the timers and
 * alarms Kiosk Satellite and Home Assistant run.
 */

#define LOG_TAG "cheesecake-clockd"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <sys/socket.h>

#include <string>
#include <vector>

#include <cutils/properties.h>
#include <cutils/sockets.h>
#include <log/log.h>

namespace {

constexpr int kCols = 21;
constexpr int kRows = 5;
constexpr int kFrames = 3;
constexpr int kChannels = 36;
constexpr int kTimerSlot = 106;
constexpr int kAlarmSlot = 107;
constexpr const char* kAmbient = "/sys/bus/iio/devices/iio:device0/in_intensity0_raw";

using Column = unsigned char;  // bit r set: row r (0 = top) is lit
using Columns = std::vector<Column>;

std::string g_frames[kFrames];
int g_frame_fds[kFrames] = {-1, -1, -1};

bool write_file(const std::string& path, const std::string& value) {
    int fd = open(path.c_str(), O_WRONLY | O_CLOEXEC);
    if (fd < 0) return false;
    bool ok = write(fd, value.data(), value.size()) == (ssize_t)value.size();
    close(fd);
    return ok;
}

std::string read_file(const char* path) {
    char buf[64];
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return "";
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) return "";
    buf[n] = '\0';
    return buf;
}

// The class devices of the three frames, whichever chips the board has.
bool find_frames() {
    DIR* dir = opendir("/sys/class/leds");
    if (!dir) return false;
    struct dirent* de;
    while ((de = readdir(dir)) != nullptr) {
        std::string name(de->d_name);
        for (int i = 0; i < kFrames; ++i) {
            std::string suffix = ":frame_" + std::to_string(i);
            if (name.size() > suffix.size() &&
                name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0) {
                g_frames[i] = "/sys/class/leds/" + name;
            }
        }
    }
    closedir(dir);
    for (int i = 0; i < kFrames; ++i) {
        if (g_frames[i].empty() || access((g_frames[i] + "/frame").c_str(), W_OK) != 0) return false;
    }
    for (int i = 0; i < kFrames; ++i) {
        g_frame_fds[i] = open((g_frames[i] + "/frame").c_str(), O_WRONLY | O_CLOEXEC);
    }
    return true;
}

void write_brightness(int level) {
    std::string value = std::to_string(level);
    for (int i = 0; i < kFrames; ++i) write_file(g_frames[i] + "/brightness", value);
}

void write_grid(const Column grid[kCols], bool timer, bool alarm) {
    unsigned char slots[kFrames * kChannels] = {};
    for (int col = 0; col < kCols; ++col) {
        for (int row = 0; row < kRows; ++row) {
            if (grid[col] & (1 << row)) slots[1 + col * kRows + row] = 0xff;
        }
    }
    if (timer) slots[kTimerSlot] = 0xff;
    if (alarm) slots[kAlarmSlot] = 0xff;
    static const char kHex[] = "0123456789abcdef";
    for (int f = 0; f < kFrames; ++f) {
        char hex[kChannels * 2];
        for (int c = 0; c < kChannels; ++c) {
            unsigned char v = slots[f * kChannels + c];
            hex[c * 2] = kHex[v >> 4];
            hex[c * 2 + 1] = kHex[v & 0xf];
        }
        if (g_frame_fds[f] < 0 || pwrite(g_frame_fds[f], hex, sizeof(hex), 0) != (ssize_t)sizeof(hex)) {
            write_file(g_frames[f] + "/frame", std::string(hex, sizeof(hex)));
        }
    }
}

// 4x5 digits: 4 + 1 + 4 + 1 + 1 + 1 + 4 + 1 + 4 = 21 columns for HH:MM.
// Each row's bits read left to right from bit 3.
const unsigned char kClockDigits[10][kRows] = {
    {0b0110, 0b1001, 0b1001, 0b1001, 0b0110}, {0b0010, 0b0110, 0b0010, 0b0010, 0b0111},
    {0b1110, 0b0001, 0b0110, 0b1000, 0b1111}, {0b1110, 0b0001, 0b0110, 0b0001, 0b1110},
    {0b1001, 0b1001, 0b1111, 0b0001, 0b0001}, {0b1111, 0b1000, 0b1110, 0b0001, 0b1110},
    {0b0111, 0b1000, 0b1110, 0b1001, 0b0110}, {0b1111, 0b0001, 0b0010, 0b0100, 0b0100},
    {0b0110, 0b1001, 0b0110, 0b1001, 0b0110}, {0b0110, 0b1001, 0b0111, 0b0001, 0b1110},
};

void draw_digit(Column grid[kCols], int x0, int digit) {
    for (int row = 0; row < kRows; ++row) {
        for (int dx = 0; dx < 4; ++dx) {
            if ((kClockDigits[digit][row] >> (3 - dx)) & 1) grid[x0 + dx] |= 1 << row;
        }
    }
}

void draw_dash(Column grid[kCols], int x0) {
    for (int dx = 0; dx < 4; ++dx) grid[x0 + dx] |= 1 << 2;
}

struct Glyph {
    char ch;
    unsigned char width;
    unsigned char rows[kRows];  // bits read left to right from bit width - 1
};

const Glyph kFont[] = {
    {' ', 2, {0, 0, 0, 0, 0}},
    {'0', 3, {0b111, 0b101, 0b101, 0b101, 0b111}}, {'1', 3, {0b010, 0b110, 0b010, 0b010, 0b111}},
    {'2', 3, {0b111, 0b001, 0b111, 0b100, 0b111}}, {'3', 3, {0b111, 0b001, 0b111, 0b001, 0b111}},
    {'4', 3, {0b101, 0b101, 0b111, 0b001, 0b001}}, {'5', 3, {0b111, 0b100, 0b111, 0b001, 0b111}},
    {'6', 3, {0b111, 0b100, 0b111, 0b101, 0b111}}, {'7', 3, {0b111, 0b001, 0b010, 0b010, 0b010}},
    {'8', 3, {0b111, 0b101, 0b111, 0b101, 0b111}}, {'9', 3, {0b111, 0b101, 0b111, 0b001, 0b111}},
    {'A', 3, {0b010, 0b101, 0b111, 0b101, 0b101}}, {'B', 3, {0b110, 0b101, 0b110, 0b101, 0b110}},
    {'C', 3, {0b011, 0b100, 0b100, 0b100, 0b011}}, {'D', 3, {0b110, 0b101, 0b101, 0b101, 0b110}},
    {'E', 3, {0b111, 0b100, 0b110, 0b100, 0b111}}, {'F', 3, {0b111, 0b100, 0b110, 0b100, 0b100}},
    {'G', 3, {0b011, 0b100, 0b101, 0b101, 0b011}}, {'H', 3, {0b101, 0b101, 0b111, 0b101, 0b101}},
    {'I', 3, {0b111, 0b010, 0b010, 0b010, 0b111}}, {'J', 3, {0b001, 0b001, 0b001, 0b101, 0b010}},
    {'K', 3, {0b101, 0b101, 0b110, 0b101, 0b101}}, {'L', 3, {0b100, 0b100, 0b100, 0b100, 0b111}},
    {'M', 5, {0b10001, 0b11011, 0b10101, 0b10001, 0b10001}},
    {'N', 4, {0b1001, 0b1101, 0b1011, 0b1001, 0b1001}},
    {'O', 3, {0b010, 0b101, 0b101, 0b101, 0b010}}, {'P', 3, {0b110, 0b101, 0b110, 0b100, 0b100}},
    {'Q', 4, {0b0110, 0b1001, 0b1001, 0b1010, 0b0101}},
    {'R', 3, {0b110, 0b101, 0b110, 0b101, 0b101}}, {'S', 3, {0b011, 0b100, 0b010, 0b001, 0b110}},
    {'T', 3, {0b111, 0b010, 0b010, 0b010, 0b010}}, {'U', 3, {0b101, 0b101, 0b101, 0b101, 0b111}},
    {'V', 3, {0b101, 0b101, 0b101, 0b101, 0b010}},
    {'W', 5, {0b10001, 0b10001, 0b10101, 0b11011, 0b10001}},
    {'X', 3, {0b101, 0b101, 0b010, 0b101, 0b101}}, {'Y', 3, {0b101, 0b101, 0b010, 0b010, 0b010}},
    {'Z', 3, {0b111, 0b001, 0b010, 0b100, 0b111}},
    {':', 1, {0, 1, 0, 1, 0}}, {'.', 1, {0, 0, 0, 0, 1}}, {',', 2, {0, 0, 0, 0b01, 0b10}},
    {'-', 3, {0, 0, 0b111, 0, 0}}, {'+', 3, {0, 0b010, 0b111, 0b010, 0}},
    {'!', 1, {1, 1, 1, 0, 1}}, {'?', 3, {0b110, 0b001, 0b010, 0b000, 0b010}},
    {'/', 3, {0b001, 0b001, 0b010, 0b100, 0b100}}, {'%', 3, {0b101, 0b001, 0b010, 0b100, 0b101}},
    {'=', 3, {0, 0b111, 0, 0b111, 0}}, {'(', 2, {0b01, 0b10, 0b10, 0b10, 0b01}},
    {')', 2, {0b10, 0b01, 0b01, 0b01, 0b10}}, {'<', 3, {0b001, 0b010, 0b100, 0b010, 0b001}},
    {'>', 3, {0b100, 0b010, 0b001, 0b010, 0b100}}, {'*', 2, {0b11, 0b11, 0, 0, 0}},
};

const Glyph* glyph_for(char ch) {
    if (ch >= 'a' && ch <= 'z') ch = ch - 'a' + 'A';
    for (const Glyph& g : kFont) {
        if (g.ch == ch) return &g;
    }
    return &kFont[0];
}

// The text's columns, one blank column between characters. Bytes outside the
// font, UTF-8 included, show as spaces.
Columns render_text(const std::string& text) {
    Columns cols;
    for (size_t i = 0; i < text.size(); ++i) {
        if ((text[i] & 0xc0) == 0x80) continue;  // UTF-8 continuation byte
        const Glyph* g = glyph_for(text[i]);
        for (int dx = 0; dx < g->width; ++dx) {
            Column col = 0;
            for (int row = 0; row < kRows; ++row) {
                if ((g->rows[row] >> (g->width - 1 - dx)) & 1) col |= 1 << row;
            }
            cols.push_back(col);
        }
        if (i + 1 < text.size()) cols.push_back(0);
    }
    return cols;
}

int prop_int(const char* name, int fallback) {
    return property_get_int32(name, fallback);
}

// The room's light from the TSL2540, 0 to 800 and above, as 20 to 180.
int ambient_brightness() {
    std::string raw = read_file(kAmbient);
    if (raw.empty()) return 100;
    int v = atoi(raw.c_str());
    if (v < 0) v = 0;
    if (v > 800) v = 800;
    return 20 + v * 160 / 800;
}

void render_clock(Column grid[kCols], const struct tm& now, bool have_time, bool h24) {
    if (!have_time) {
        draw_dash(grid, 0);
        draw_dash(grid, 5);
        draw_dash(grid, 12);
        draw_dash(grid, 17);
        return;
    }
    int hour = now.tm_hour;
    if (!h24) {
        hour %= 12;
        if (hour == 0) hour = 12;
    }
    if (h24 || hour >= 10) draw_digit(grid, 0, hour / 10);
    draw_digit(grid, 5, hour % 10);
    if (now.tm_sec % 2 == 0) grid[10] |= (1 << 1) | (1 << 3);
    draw_digit(grid, 12, now.tm_min / 10);
    draw_digit(grid, 17, now.tm_min % 10);
}

// The socket's clients and what each one set.
constexpr const char* kSocket = "cheesecake-clockd";
constexpr size_t kMaxClients = 8;
constexpr size_t kMaxLine = 256;

struct Client {
    int fd;
    std::string pending;
    bool timer = false;
    bool alarm = false;
    std::string text;
    unsigned long text_order = 0;
};

int g_listen = -1;
std::vector<Client> g_clients;
unsigned long g_text_order = 0;

void open_socket() {
    g_listen = android_get_control_socket(kSocket);
    if (g_listen < 0) {
        ALOGW("no %s socket from init; showing only the time", kSocket);
        return;
    }
    fcntl(g_listen, F_SETFL, fcntl(g_listen, F_GETFL) | O_NONBLOCK);
    if (listen(g_listen, 4) != 0) {
        ALOGE("listen on %s: %s", kSocket, strerror(errno));
        close(g_listen);
        g_listen = -1;
    }
}

// One line from a client. True when it changed what the display shows.
bool apply_line(Client& c, const std::string& line) {
    if (line == "timer 0" || line == "timer 1") {
        bool on = line.back() == '1';
        if (on == c.timer) return false;
        c.timer = on;
        return true;
    }
    if (line == "alarm 0" || line == "alarm 1") {
        bool on = line.back() == '1';
        if (on == c.alarm) return false;
        c.alarm = on;
        return true;
    }
    if (line == "text" || line.compare(0, 5, "text ") == 0) {
        std::string text = line.size() > 5 ? line.substr(5) : "";
        if (text == c.text) return false;
        c.text = text;
        c.text_order = ++g_text_order;
        return true;
    }
    ALOGW("unknown command from a client: %.40s", line.c_str());
    return false;
}

// Reads what a client sent. False when it is gone.
bool read_client(Client& c, bool* changed) {
    char buf[512];
    for (;;) {
        ssize_t n = recv(c.fd, buf, sizeof(buf), MSG_DONTWAIT);
        if (n == 0) return false;
        if (n < 0) return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
        c.pending.append(buf, n);
        size_t end;
        while ((end = c.pending.find('\n')) != std::string::npos) {
            std::string line = c.pending.substr(0, end);
            c.pending.erase(0, end + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (apply_line(c, line)) *changed = true;
        }
        if (c.pending.size() > kMaxLine) return false;
    }
}

// Waits for clients until the deadline. Returns early, true, when one of
// them changed what the display shows.
bool serve_clients(const struct timespec& deadline) {
    for (;;) {
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        long ms = (deadline.tv_sec - now.tv_sec) * 1000 + (deadline.tv_nsec - now.tv_nsec) / 1000000;
        if (ms <= 0) return false;

        std::vector<struct pollfd> fds;
        if (g_listen >= 0) fds.push_back({g_listen, POLLIN, 0});
        for (const Client& c : g_clients) fds.push_back({c.fd, POLLIN, 0});
        if (fds.empty()) {
            usleep(ms * 1000);
            return false;
        }
        int ready = poll(fds.data(), fds.size(), (int)ms);
        if (ready < 0 && errno == EINTR) continue;
        if (ready < 0) {
            usleep(ms * 1000);
            return false;
        }
        if (ready == 0) return false;

        bool changed = false;
        size_t first = g_listen >= 0 ? 1 : 0;
        // Clients first, by index from the back, so dropping one keeps the
        // others' indices.
        for (size_t i = g_clients.size(); i-- > 0;) {
            if (!(fds[first + i].revents & (POLLIN | POLLHUP | POLLERR))) continue;
            Client& c = g_clients[i];
            if (!read_client(c, &changed)) {
                if (c.timer || c.alarm || !c.text.empty()) changed = true;
                close(c.fd);
                g_clients.erase(g_clients.begin() + i);
            }
        }
        if (first && (fds[0].revents & POLLIN)) {
            int fd = accept4(g_listen, nullptr, nullptr, SOCK_CLOEXEC | SOCK_NONBLOCK);
            if (fd >= 0) {
                if (g_clients.size() >= kMaxClients) {
                    close(fd);
                } else {
                    Client c;
                    c.fd = fd;
                    g_clients.push_back(c);
                }
            }
        }
        if (changed) return true;
    }
}

bool clients_timer() {
    for (const Client& c : g_clients) if (c.timer) return true;
    return false;
}

bool clients_alarm() {
    for (const Client& c : g_clients) if (c.alarm) return true;
    return false;
}

// The latest text a client set, or empty.
std::string clients_text() {
    const Client* latest = nullptr;
    for (const Client& c : g_clients) {
        if (!c.text.empty() && (!latest || c.text_order > latest->text_order)) latest = &c;
    }
    return latest ? latest->text : "";
}

void add_ms(struct timespec* t, long ms) {
    t->tv_nsec += ms * 1000000;
    t->tv_sec += t->tv_nsec / 1000000000;
    t->tv_nsec %= 1000000000;
}

bool reached(const struct timespec& now, const struct timespec& t) {
    return now.tv_sec > t.tv_sec || (now.tv_sec == t.tv_sec && now.tv_nsec >= t.tv_nsec);
}

}  // namespace

int main() {
    // The LED drivers probe late on some boards: wait up to a minute.
    for (int i = 0; i < 60 && !find_frames(); ++i) sleep(1);
    if (g_frames[0].empty() || g_frame_fds[0] < 0) {
        ALOGI("no clock display frames under /sys/class/leds; nothing to do");
        for (;;) pause();
    }
    ALOGI("clock display on %s", g_frames[0].c_str());
    open_socket();

    int last_brightness = -1;
    size_t last_width = 0;
    size_t scroll = 0;
    // A client's change draws at once. The scroll and the colon move only on
    // the tick, so a countdown that changes every second does not speed them.
    struct timespec next_tick;
    clock_gettime(CLOCK_MONOTONIC, &next_tick);

    for (;;) {
        struct timespec now_mono;
        clock_gettime(CLOCK_MONOTONIC, &now_mono);
        bool tick = reached(now_mono, next_tick);

        Column grid[kCols] = {};
        bool enabled = prop_int("persist.cheesecake.clock", 1) != 0;
        int brightness = 0;
        if (enabled) {
            brightness = prop_int("persist.cheesecake.clock_brightness", 0);
            if (brightness <= 0 || brightness > 255) brightness = ambient_brightness();
        }
        if (brightness != last_brightness) {
            write_brightness(brightness);
            last_brightness = brightness;
        }

        std::string text = clients_text();
        Columns cols = render_text(text);
        if (cols.size() != last_width) {
            last_width = cols.size();
            scroll = 0;
        }

        useconds_t pause_us = 250000;
        if (enabled && !text.empty()) {
            if (cols.size() <= (size_t)kCols) {
                size_t offset = (kCols - cols.size()) / 2;
                for (size_t x = 0; x < cols.size(); ++x) grid[offset + x] = cols[x];
            } else {
                // Enter from the right, leave to the left, a short gap, again.
                size_t total = kCols + cols.size() + 6;
                for (int x = 0; x < kCols; ++x) {
                    long src = (long)(scroll % total) + x - kCols;
                    if (src >= 0 && src < (long)cols.size()) grid[x] = cols[src];
                }
                if (tick) scroll = (scroll + 1) % total;
                pause_us = 200000;
            }
        } else if (enabled) {
            time_t t = time(nullptr);
            struct tm now;
            localtime_r(&t, &now);
            // Before the network time arrives the clock reads 1970 or the
            // build date: show dashes rather than a wrong time.
            bool have_time = now.tm_year + 1900 >= 2025;
            render_clock(grid, now, have_time, prop_int("persist.cheesecake.clock_24h", 1) != 0);
        }
        // The marks stay on with the display; off, everything is dark.
        bool timer = enabled && clients_timer();
        bool alarm = enabled && clients_alarm();
        write_grid(grid, timer, alarm);
        if (tick) {
            next_tick = now_mono;
            add_ms(&next_tick, pause_us / 1000);
        }
        serve_clients(next_tick);
    }
}
