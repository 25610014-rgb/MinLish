#ifndef UUID_H
#define UUID_H

#include <array>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>

/** RFC 4122–style 128-bit identifier (random v4 + helpers). No Boost required. */
struct Uuid {
    std::array<uint8_t, 16> data{};

    bool is_nil() const {
        for (uint8_t b : data) {
            if (b != 0)
                return false;
        }
        return true;
    }

    friend bool operator==(Uuid a, Uuid b) { return a.data == b.data; }
    friend bool operator!=(Uuid a, Uuid b) { return !(a == b); }
    friend bool operator<(Uuid a, Uuid b) { return a.data < b.data; }
};

inline int hexNibble(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

inline Uuid makeUuid() {
    Uuid u;
    std::random_device rd;
    for (size_t i = 0; i < u.data.size(); ++i)
        u.data[i] = static_cast<uint8_t>(rd());
    u.data[6] = static_cast<uint8_t>((u.data[6] & 0x0F) | 0x40);
    u.data[8] = static_cast<uint8_t>((u.data[8] & 0x3F) | 0x80);
    return u;
}

inline std::string uuidToString(const Uuid& u) {
    char buf[37];
    const uint8_t* d = u.data.data();
    std::snprintf(buf,
                  sizeof(buf),
                  "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
                  d[0],
                  d[1],
                  d[2],
                  d[3],
                  d[4],
                  d[5],
                  d[6],
                  d[7],
                  d[8],
                  d[9],
                  d[10],
                  d[11],
                  d[12],
                  d[13],
                  d[14],
                  d[15]);
    return std::string(buf);
}

inline Uuid uuidFromString(const std::string& s) {
    Uuid u;
    if (s.empty())
        return u;
    size_t pos = 0;
    for (size_t i = 0; i < u.data.size(); ++i) {
        while (pos < s.size() && s[pos] == '-')
            ++pos;
        if (pos + 1 >= s.size())
            return Uuid();
        int hi = hexNibble(s[pos]);
        int lo = hexNibble(s[pos + 1]);
        if (hi < 0 || lo < 0)
            return Uuid();
        u.data[i] = static_cast<uint8_t>((hi << 4) | lo);
        pos += 2;
    }
    while (pos < s.size() && s[pos] == '-')
        ++pos;
    if (pos != s.size())
        return Uuid();
    return u;
}

/** Deterministic UUID-like id for legacy integer keys in JSON (stable per key string). */
inline Uuid stableLegacyId(const std::string& key) {
    Uuid u;
    uint64_t h0 = 1469598103934665603ull;
    uint64_t h1 = 1099511628211ull;
    for (unsigned char c : key) {
        h0 ^= c;
        h0 *= 1099511628211ull;
        h1 = (h1 << 7) + h1 + c;
    }
    std::memcpy(u.data.data(), &h0, 8);
    std::memcpy(u.data.data() + 8, &h1, 8);
    u.data[6] = static_cast<uint8_t>((u.data[6] & 0x0F) | 0x50);
    u.data[8] = static_cast<uint8_t>((u.data[8] & 0x3F) | 0x80);
    return u;
}

#endif
