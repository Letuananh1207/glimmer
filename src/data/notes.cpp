#include "notes.h"
#include <Arduino.h>
#include <LittleFS.h>
#include <time.h>
#include "note_core.h"

namespace {

const char kDir[] PROGMEM = "/notes";

void pathOf(const char* name, char* out, size_t n) { snprintf_P(out, n, PSTR("/notes/%s.txt"), name); }

// The epoch on a note's first line ("@1795500000"), 0 when missing.
uint32_t epochOf(File& f) {
    char b[16];
    const int n = f.readBytesUntil('\n', b, sizeof(b) - 1);
    b[n > 0 ? n : 0] = 0;
    return b[0] == '@' ? (uint32_t)strtoul(b + 1, nullptr, 10) : 0;
}

}  // namespace

namespace Notes {

void add(const char* agent, const char* project, const char* message) {
    if (!message || !*message) return;
    char dir[8];
    strncpy_P(dir, kDir, sizeof(dir));
    LittleFS.mkdir(dir);
    char name[24], path[40], tmp[24];
    NoteCore::fileName(project, name, sizeof(name));
    pathOf(name, path, sizeof(path));
    strncpy_P(tmp, PSTR("/notes/up.tmp"), sizeof(tmp));
    const time_t now = time(nullptr);
    const uint32_t at = now > 1000000000L ? (uint32_t)now : 0;
    File o = LittleFS.open(tmp, "w");
    if (!o) return;
    char head[96];
    struct tm t;
    localtime_r(&now, &t);
    o.printf_P(PSTR("@%lu\n"), (unsigned long)at);
    if (at) snprintf_P(head, sizeof(head), PSTR("%s \xC2\xB7 %s \xC2\xB7 %02d:%02d\n"), agent, project, t.tm_hour, t.tm_min);
    else snprintf_P(head, sizeof(head), PSTR("%s \xC2\xB7 %s\n"), agent, project);
    o.print(head);
    o.print(message);
    o.print(F("\n\n"));
    size_t used = o.size();
    File i = LittleFS.open(path, "r");
    if (i) {
        epochOf(i);
        const size_t body = i.position();
        // The older entries that still fit: up to the last "\n\n" within the room left.
        size_t keep = 0, pos = 0;
        int prev = -1;
        while (i.available()) {
            const int c = i.read();
            pos++;
            if (c == '\n' && prev == '\n') { if (used + pos <= kMaxBytes) keep = pos; else break; }
            prev = c;
        }
        i.seek(body, SeekSet);
        uint8_t buf[128];
        while (keep) {
            const size_t n = i.read(buf, keep < sizeof(buf) ? keep : sizeof(buf));
            if (!n) break;
            o.write(buf, n);
            keep -= n;
        }
        i.close();
    }
    o.close();
    LittleFS.remove(path);
    LittleFS.rename(tmp, path);
    // At most kMaxFiles notes: the oldest goes.
    Info all[kMaxFiles + 1];
    const int n = list(all, kMaxFiles + 1);
    if (n > kMaxFiles) {
        pathOf(all[n - 1].name, path, sizeof(path));
        LittleFS.remove(path);
    }
}

int list(Info* out, int max) {
    char dir[8];
    strncpy_P(dir, kDir, sizeof(dir));
    Dir d = LittleFS.openDir(dir);
    int n = 0;
    while (d.next()) {
        String f = d.fileName();
        if (!f.endsWith(F(".txt")) || f.length() > 27) continue;
        Info it;
        strncpy(it.name, f.c_str(), sizeof(it.name) - 1);
        it.name[sizeof(it.name) - 1] = 0;
        char* dot = strrchr(it.name, '.');
        if (dot) *dot = 0;
        File h = d.openFile("r");
        it.at = h ? epochOf(h) : 0;
        if (h) h.close();
        // insertion, newest first (the oldest falls off when full)
        int k;
        if (n < max) k = n++;
        else if (it.at <= out[max - 1].at) continue;
        else k = max - 1;
        while (k > 0 && out[k - 1].at < it.at) { out[k] = out[k - 1]; k--; }
        out[k] = it;
    }
    return n;
}

namespace {
struct Ctx { int from, n, i; LineFn fn; void* ctx; };
}

int lines(const char* name, int from, int n, LineFn fn, void* ctx, bool count) {
    char path[40];
    pathOf(name, path, sizeof(path));
    File f = LittleFS.open(path, "r");
    if (!f) return 0;
    epochOf(f);
    Ctx c{from, n, 0, fn, ctx};
    auto w = NoteCore::wrap([&c](const char* s, int len) {
        if (c.i >= c.from && c.i < c.from + c.n && c.fn) c.fn(c.i, s, len, c.ctx);
        c.i++;
    });
    uint8_t buf[64];
    while (f.available() && (count || c.i < from + n)) {
        const int k = f.read(buf, sizeof(buf));
        for (int j = 0; j < k; j++) w.push((char)buf[j]);
    }
    w.end();
    f.close();
    return c.i;
}

}  // namespace Notes
