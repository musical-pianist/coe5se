#pragma once

#include "unseen_letters.h"

#define UNSEEN_TEXT_BUFFERS 4

static const char *textToDraw(const char *text) {
    static char kept[UNSEEN_TEXT_BUFFERS][MESSAGE_BOX_TEXT_SIZE];
    static int next;
    const char *drawn = leaveOutUnseenLetters(text, kept[next], sizeof kept[next]);
    if (drawn != text) next = (next + 1) % UNSEEN_TEXT_BUFFERS;
    return drawn;
}
