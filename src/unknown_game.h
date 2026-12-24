#pragma once

#define OFFICIAL_BLOCK_PROMPT_LINE "Multiplayer on Illwinter servers not blocked on this version."
#define UNKNOWN_GAME_MODS_SHOWN 12

static void unknownGamePrompt(char *text, size_t size, int blockFound, int canLoad, int canLeaveOut) {
    size_t n = 0;
    int ticked = 0;
    for (int i = 0; i < leftOutModCount; i++) ticked += leftOutMods[i].ticked;
    text[0] = '\0';
    appendText(text, size, &n, "This CoE5SE was made for CoE5 %s, not this version. %s", KNOWN_BUILDS[KNOWN_BUILD_COUNT - 1].gameVersion,
               canLoad ? "Load mods anyway?" : "CoE5SE is off until its update for this version.");
    if (ticked)
        appendText(text, size, &n, "\n\n%s", !canLeaveOut ? "Without CoE5SE the game stops at these mods. Quit there keeps them enabled:"
                                             : canLoad    ? "No leaves these mods out of this launch, since they need CoE5SE. They stay enabled:"
                                                          : "These mods need CoE5SE and are left out until then. They stay enabled:");
    for (int i = 0, shown = 0; i < leftOutModCount && shown < ticked; i++) {
        if (!leftOutMods[i].ticked) continue;
        if (shown == UNKNOWN_GAME_MODS_SHOWN && ticked > shown + 1) {
            appendText(text, size, &n, "\nand %d more", ticked - shown);
            break;
        }
        appendText(text, size, &n, "\n%.60s", leftOutMods[i].name);
        shown++;
    }
    if (!blockFound) appendText(text, size, &n, "\n\n%s", OFFICIAL_BLOCK_PROMPT_LINE);
}

static int askLoadOnUnknownGame(int blockFound, int canLoad, int canLeaveOut) {
    char text[2048];
    unknownGamePrompt(text, sizeof text, blockFound, canLoad, canLeaveOut);
#ifdef __APPLE__
    CFStringRef message = CFStringCreateWithCString(NULL, text, kCFStringEncodingUTF8);
    CFOptionFlags response = kCFUserNotificationDefaultResponse;
    CFUserNotificationDisplayAlert(0, kCFUserNotificationCautionAlertLevel, NULL, NULL, NULL, CFSTR("CoE5SE: Unknown game version"), message,
                                   canLoad ? CFSTR("No") : CFSTR("Ok"), canLoad ? CFSTR("Yes") : NULL, NULL, &response);
    if (message) CFRelease(message);
    return canLoad && response == kCFUserNotificationAlternateResponse;
#else
    UINT kind = (canLoad ? MB_YESNO | MB_DEFBUTTON2 : MB_OK) | MB_ICONWARNING | MB_TOPMOST | MB_SETFOREGROUND;
    return MessageBoxA(NULL, text, "CoE5SE: Unknown game version", kind) == IDYES;
#endif
}

static int dataAnchorsHold(void) {
    const unsigned char *code;
    const char *moved = "no_code_section";
    size_t size;
    int held = findGameCode(gameBase, &code, &size) ? countDataAnchors(code, size, (uintptr_t)(code - gameBase), &moved) : 0;
    int ok = held == DATA_ANCHOR_COUNT;
    writeLog("data_anchors_check", "match=%d held=%d of %d%s%s", ok, held, DATA_ANCHOR_COUNT, ok ? "" : " reason=game_data_moved first=", ok ? "" : moved);
    return ok;
}

static int modCommandCallHolds(void) {
    const SiteInfo *site = &SITES[SITE_MOD_COMMAND];
    const unsigned char *target = gameBase + site->targetRva;
    int calls = 0, match = 0;
    for (; calls < MAX_SITE_CALLS && site->rvas[calls]; calls++) {
        const unsigned char *call = gameBase + site->rvas[calls];
#ifdef __APPLE__
        match += (blTarget(call) ? blTarget(call) : bTarget(call)) == target;
#else
        match += isSiteCall(call, target, NULL);
#endif
    }
    int ok = calls && match == calls;
    writeLog("mod_command_call_check", "match=%d%s", ok, ok ? "" : " reason=not_the_expected_call");
    return ok;
}

static int chooseUnknownGameLoad(int blockFound) {
    gameDataUntrusted = 1;
    listModsNeedingCoe5se();
    int canLoad = dataAnchorsHold() && modCommandCallHolds(), canLeaveOut = canLeaveModsOut();
    int load = askLoadOnUnknownGame(blockFound, canLoad, canLeaveOut);
    writeLog("unknown_game_answer", "load=%d yes_offered=%d mods_needing_coe5se=%d", load, canLoad, leftOutModCount);
    if (load) gameDataUntrusted = 0;
    else if (canLeaveOut) installLeftOutMods();
    return load;
}
