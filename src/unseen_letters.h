#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define FALLBACK_BAD_BYTE 0xfffd

static int fallbackReadLetter(const unsigned char *s, size_t n, uint32_t *code) {
    unsigned char c = s[0];
    int length = c < 0x80 ? 1 : (c & 0xe0) == 0xc0 ? 2 : (c & 0xf0) == 0xe0 ? 3 : (c & 0xf8) == 0xf0 ? 4 : 0;
    *code = FALLBACK_BAD_BYTE;
    if (length == 1) *code = c;
    if (length <= 1 || (size_t)length > n) return 1;
    uint32_t value = c & (0x7f >> length);
    for (int i = 1; i < length; i++) {
        if ((s[i] & 0xc0) != 0x80) return 1;
        value = value << 6 | (s[i] & 0x3f);
    }
    static const uint32_t LEAST[5] = {0, 0, 0x80, 0x800, 0x10000};
    if (value < LEAST[length] || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff)) return 1;
    *code = value;
    return length;
}

static __attribute__((unused)) int fallbackJoinsPrevious(uint32_t code) {
    return (code >= 0x300 && code <= 0x36f) || (code >= 0x1ab0 && code <= 0x1aff) || (code >= 0x1dc0 && code <= 0x1dff) ||
           (code >= 0x20d0 && code <= 0x20ff) || (code >= 0xfe20 && code <= 0xfe2f) || (code >= 0xfe00 && code <= 0xfe0f) ||
           code == 0x200d || (code >= 0x1f3fb && code <= 0x1f3ff) || (code >= 0xe0020 && code <= 0xe007f) ||
           (code >= 0xe0100 && code <= 0xe01ef);
}

static int fallbackDrawsNothing(uint32_t code) {
    return (code >= 0x200b && code <= 0x200f) || (code >= 0x2060 && code <= 0x2064) || (code >= 0xfe00 && code <= 0xfe0f) ||
           code == 0xfeff || (code >= 0xe0000 && code <= 0xe0fff);
}

static int letterHasNoWidth(uint32_t code) {
    return fallbackDrawsNothing(code) || code == 0xad || code == 0x34f || code == 0x61c || code == 0x70f || code == 0x17b4 || code == 0x17b5 ||
           (code >= 0x180b && code <= 0x180e) || code == 0x200a || (code >= 0x2028 && code <= 0x202e) || (code >= 0x205f && code <= 0x206f) ||
           (code >= 0xfff0 && code <= 0xfffb) || (code >= 0x1d173 && code <= 0x1d17a);
}

static int textDraws(const char *text, size_t n) {
    for (size_t at = 0; at < n && text[at];) {
        uint32_t code;
        at += (size_t)fallbackReadLetter((const unsigned char *)text + at, n - at, &code);
        if (!letterHasNoWidth(code)) return 1;
    }
    return 0;
}

static __attribute__((unused)) int textDrawsNothing(const char *text) { return text && text[0] && !textDraws(text, strlen(text)); }

static __attribute__((unused)) const char *leaveOutUnseenLetters(const char *text, char *out, size_t size) {
    const unsigned char *s = (const unsigned char *)text;
    size_t first = 0;
    while (s[first] && s[first] < 0x80) first++;
    if (!s[first]) return text;
    size_t n = first + strlen(text + first), o = 0;
    int wordStart = 1, left = 0;
    for (size_t at = 0; at < n;) {
        uint32_t code;
        size_t length = (size_t)fallbackReadLetter(s + at, n - at, &code);
        if (wordStart && letterHasNoWidth(code)) left = 1;
        else {
            if (o + length >= size) break;
            memcpy(out + o, s + at, length);
            o += length;
            wordStart = code == ' ' || code == '\n' || code == '\r';
        }
        at += length;
    }
    out[o] = '\0';
    return left ? out : text;
}
