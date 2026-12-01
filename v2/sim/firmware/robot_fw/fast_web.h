// fast_web.h - the robot's web server on port 80, replacing the ESP32 core's WebServer (same calls: on, arg, hasArg,
// send, sendHeader, setContentLength, sendContent, handleClient), so the page handlers did not change.
//
// Why: the core WebServer serves ONE connection at a time and waits up to 5 s for a connection that has not sent
// its request yet. Browsers open such spare connections all the time, so every button and every status poll sat in
// a queue for seconds ("nothing presses, everything lags"). This one keeps 6 connections at once, reads whatever has
// arrived without waiting, answers each complete request immediately and drops silent connections after 3 s.
// Every answer closes its connection (no keep-alive). Called from loop() only.
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <functional>
#include <vector>
#ifndef CONTENT_LENGTH_UNKNOWN
#define CONTENT_LENGTH_UNKNOWN ((size_t)-1)
#endif

class FastWeb {
public:
    explicit FastWeb(int port) : srv_(port) {}
    void begin() { srv_.begin(); srv_.setNoDelay(true); }
    void on(const char* path, int /*method: any*/, std::function<void()> fn) { routes_.push_back({String(path), fn}); }

    void handleClient() {
        while (srv_.hasClient()) {  // take every waiting connection; if all slots are busy, drop the oldest one
            WiFiClient n = srv_.accept();
            int k = -1;
            for (int i = 0; i < N && k < 0; ++i) if (!s_[i].c || !s_[i].c.connected()) k = i;
            if (k < 0) { k = 0; for (int i = 1; i < N; ++i) if (s_[i].t0 < s_[k].t0) k = i; s_[k].c.stop(); }
            s_[k].c = n; s_[k].c.setNoDelay(true); s_[k].req = ""; s_[k].req.reserve(640); s_[k].t0 = millis();
        }
        for (int i = 0; i < N; ++i) {
            Slot& s = s_[i];
            if (!s.c) continue;
            // Read in blocks (byte-by-byte += re-allocated the String constantly and fragmented the heap).
            int av;
            while ((av = s.c.available()) > 0 && s.req.length() < 12000) {
                uint8_t tmp[256];
                int got = s.c.read(tmp, av < (int)sizeof tmp ? av : (int)sizeof tmp);
                if (got <= 0) break;
                s.req.concat((const char*)tmp, got);
            }
            int he = s.req.indexOf("\r\n\r\n");
            if (he >= 0) {
                int need = 0, cl = indexOfNoCase(s.req, "content-length:");
                if (cl >= 0 && cl < he) need = s.req.substring(cl + 15, s.req.indexOf("\r\n", cl)).toInt();
                if ((int)s.req.length() - (he + 4) >= need || millis() - s.t0 > 3000) {
                    dispatch(s, he, need);
                    s.c.stop(); s.req = "";
                    continue;
                }
            }
            if (millis() - s.t0 > 3000) { s.c.stop(); s.req = ""; }  // opened but never sent a full request
        }
    }

    // ---- the WebServer-compatible part, valid inside a handler
    bool hasArg(const char* n) const { for (auto& a : args_) if (a.first == n) return true; return false; }
    String arg(const char* n) const { for (auto& a : args_) if (a.first == n) return a.second; return String(); }
    void sendHeader(const String& n, const String& v, bool = false) { extra_ += n + ": " + v + "\r\n"; }
    void setContentLength(size_t len) { chunked_ = (len == CONTENT_LENGTH_UNKNOWN); }
    void send(int code, const char* type, const String& body) {
        String h = String("HTTP/1.1 ") + code + (code == 200 ? " OK" : " Not Found") + "\r\nContent-Type: " + type +
                   "\r\nCache-Control: no-store\r\nConnection: close\r\n" + extra_;
        h += chunked_ ? String("Transfer-Encoding: chunked\r\n\r\n") : String("Content-Length: ") + body.length() + "\r\n\r\n";
        put(h.c_str(), h.length());
        if (chunked_) { if (body.length()) sendContent(body); }  // an empty part would END the chunked body
        else put(body.c_str(), body.length());
    }
    void send(int code, const char* type, const char* body) { send(code, type, String(body)); }
    // A constant body (e.g. the web page in flash) sent in pieces, WITHOUT copying it into RAM: a String copy of the
    // 18 KB page needs one free 18 KB block, which a fragmented heap may not have -> empty page.
    void sendStatic(int code, const char* type, const char* data, size_t n) {
        char h[200];
        int k = snprintf(h, sizeof h, "HTTP/1.1 %d OK\r\nContent-Type: %s\r\nCache-Control: no-store\r\nConnection: close\r\n"
                                      "Content-Length: %u\r\n\r\n", code, type, (unsigned)n);
        put(h, k);
        for (size_t o = 0; o < n; o += 1024) put(data + o, n - o < 1024 ? n - o : 1024);
    }
    // A body already in a char buffer (no String temporaries).
    void sendBuf(int code, const char* type, const char* data, size_t n) { sendStatic(code, type, data, n); }
    void sendContent(const String& part) {
        if (!chunked_) { put(part.c_str(), part.length()); return; }
        char hx[12]; snprintf(hx, sizeof hx, "%X\r\n", (unsigned)part.length());
        put(hx, strlen(hx));
        if (part.length()) put(part.c_str(), part.length());
        put("\r\n", 2);
        if (!part.length()) chunked_ = false;  // "0\r\n\r\n" ended the body
    }

    // Binary body part (may contain zero bytes, which a String cannot hold): one chunk of the chunked encoding.
    void sendRaw(const uint8_t* p, size_t n) {
        if (!n) return;
        if (!chunked_) { put((const char*)p, n); return; }
        char hx[12]; snprintf(hx, sizeof hx, "%X\r\n", (unsigned)n);
        put(hx, strlen(hx)); put((const char*)p, n); put("\r\n", 2);
    }

private:
    static const int N = 6;
    struct Slot { WiFiClient c; String req; uint32_t t0 = 0; };
    struct Route { String path; std::function<void()> fn; };
    WiFiServer srv_;
    Slot s_[N];
    std::vector<Route> routes_;
    std::vector<std::pair<String, String>> args_;
    WiFiClient* cur_ = nullptr;
    String extra_;
    bool chunked_ = false;

    static int indexOfNoCase(const String& s, const char* what) {
        String l = s; l.toLowerCase(); return l.indexOf(what);
    }
    static String decode(const String& in) {
        String o; o.reserve(in.length());
        for (size_t i = 0; i < in.length(); ++i) {
            char c = in[i];
            if (c == '+') o += ' ';
            else if (c == '%' && i + 2 < in.length()) { char h[3] = {in[i + 1], in[i + 2], 0}; o += (char)strtol(h, nullptr, 16); i += 2; }
            else o += c;
        }
        return o;
    }
    // Write everything (the TCP buffer takes it in pieces). Gives up after 2 s WITHOUT progress: long downloads keep
    // going as long as data moves, but one stuck connection can freeze loop() (= the whole web page) for 2 s at most.
    void put(const char* p, size_t n) {
        uint32_t t_progress = millis();
        while (n && cur_ && cur_->connected() && millis() - t_progress < 2000) {
            size_t w = cur_->write((const uint8_t*)p, n);
            if (w == 0) { delay(2); continue; }
            p += w; n -= w; t_progress = millis();
        }
    }
    void dispatch(Slot& s, int he, int need) {
        int sp1 = s.req.indexOf(' '), sp2 = s.req.indexOf(' ', sp1 + 1);
        if (sp1 < 0 || sp2 < 0) return;
        String target = s.req.substring(sp1 + 1, sp2), path = target, q;
        int qm = target.indexOf('?');
        if (qm >= 0) { path = target.substring(0, qm); q = target.substring(qm + 1); }
        args_.clear(); extra_ = ""; chunked_ = false; cur_ = &s.c;
        while (q.length()) {
            int amp = q.indexOf('&'); String kv = amp < 0 ? q : q.substring(0, amp);
            q = amp < 0 ? String() : q.substring(amp + 1);
            int eq = kv.indexOf('=');
            args_.push_back({decode(eq < 0 ? kv : kv.substring(0, eq)), eq < 0 ? String() : decode(kv.substring(eq + 1))});
        }
        if (need > 0) args_.push_back({String("plain"), s.req.substring(he + 4, he + 4 + need)});
        for (auto& r : routes_) if (r.path == path) { r.fn(); if (chunked_) sendContent(String()); cur_ = nullptr; return; }
        send(404, "text/plain", "not found");
        cur_ = nullptr;
    }
};
