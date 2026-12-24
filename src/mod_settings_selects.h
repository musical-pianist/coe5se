#pragma once

typedef struct {
    int key, option, line;
    int quoted, number;
    char word[24], text[SETTING_TIP_MAX + 1], source[160];
} SelectLine;

typedef struct {
    char mod[MOD_NAME_MAX];
    char name[SETTING_NAME_SIZE], owner[MOD_NAME_MAX];
    int isPage, line, in;
    int ownAbove;
    int rank;
    int logged;
    char source[160];
    SelectLine *lines;
    int lineCount, lineCapacity;
} SettingSelect;
static SettingSelect *settingSelects;
static int settingSelectCount, settingSelectCapacity;
static int scatterModRank(const char *mod);
static int settingSelectRank(const char *mod);

static void forgetSettingSelects(const char *mod) {
    int kept = 0;
    for (int i = 0; i < settingSelectCount; i++) {
        if (!_stricmp(settingSelects[i].mod, mod)) free(settingSelects[i].lines);
        else settingSelects[kept++] = settingSelects[i];
    }
    settingSelectCount = kept;
}

static const char *settingSelectWord(int isPage) { return isPage ? SELECT_SETTING_PAGE_WORD : SELECT_SETTING_WORD; }

static int readSettingSelectLine(int isPage, const BlockLine *b, SelectLine *out, SettingProblem *p) {
    memset(out, 0, sizeof *out);
    IniKey k = settingKindType(b->word) ? INI_KEY_UNKNOWN : sidecarKeyNamed(b->word);
    if (isPage && k != INI_KEY_LABEL) return settingProblem(p, "unknown_key", "%s: " SELECT_SETTING_PAGE_WORD " takes only a label line", b->word);
    if (k != INI_KEY_DEFAULT && k != INI_KEY_LABEL && k != INI_KEY_TIP && k != INI_KEY_OPTION && k != INI_KEY_OPTION_TIP)
        return settingProblem(p, "unknown_key", "%s: only the setting's mod can change this", b->word);
    out->key = k, out->line = b->line;
    snprintf(out->word, sizeof out->word, "%s", b->word);
    snprintf(out->source, sizeof out->source, "%s", b->source);
    if (b->hashInText) return settingProblem(p, "hash_in_text", "text can't hold #: the game reads it as a comment");
    const char *at = b->args;
    char value[INI_LINE_MAX + 1];
    if (k == INI_KEY_OPTION || k == INI_KEY_OPTION_TIP) {
        if (!readInt(&at, &out->option)) return settingProblem(p, "not_a_number", "%s needs a number, then its text in quotes", b->word);
        if (out->option < 0 || out->option >= SETTING_OPTIONS_MAX)
            return settingProblem(p, "too_many_options", "%s %d: a choice has options 0 to %d", b->word, out->option, SETTING_OPTIONS_MAX - 1);
    }
    skipSpaces(&at);
    if (k == INI_KEY_DEFAULT && *at != '"') {
        readWord(&at, value, sizeof value);
        if (!parseWholeNumber(value, &out->number)) return settingProblem(p, "not_a_number", "default is not a whole number");
    } else {
        if (readSidecarText(&at, b->word, value, sizeof value, p)) return 1;
        out->quoted = k == INI_KEY_DEFAULT;
        int isTip = k == INI_KEY_TIP || k == INI_KEY_OPTION_TIP;
        if (!out->quoted && checkSettingText(b->word, value, isTip ? SETTING_TIP_MAX : SETTING_TEXT_MAX, p)) return 1;
        snprintf(out->text, sizeof out->text, "%.*s", SETTING_TIP_MAX, value);
    }
    if (!isLineEnd(at)) return settingProblem(p, "trailing_text", "text after %s's value", b->word);
    return 0;
}

static int readSettingSelectMatch(IniParse *r, const IniSection *s, char owner[INI_LINE_MAX]) {
    owner[0] = '\0';
    for (int i = 0; i < sidecarBlock.count; i++) {
        const BlockLine *b = &sidecarBlock.lines[i];
        if (strcmp(b->word, MATCH_MOD_WORD)) continue;
        SettingProblem p;
        const char *at = b->args, *late = matchPlaceProblem(i - (owner[0] != '\0'), owner[0] != '\0');
        int bad = !late ? 0 : !strcmp(late, "second_match") ? settingProblem(&p, late, MATCH_MOD_WORD " twice after %s", settingSelectWord(s->type == SECTION_SELECT_PAGE))
                            : settingProblem(&p, late, MATCH_MOD_WORD " only right after %s", settingSelectWord(s->type == SECTION_SELECT_PAGE));
        if (!bad && b->hashInText) bad = settingProblem(&p, "hash_in_text", "text can't hold #: the game reads it as a comment");
        if (!bad) bad = readSidecarName(&at, owner, &p);
        if (!bad && !owner[0]) bad = settingProblem(&p, "no_mod_name", MATCH_MOD_WORD " needs a mod's name");
        if (!bad && !isLineEnd(at)) bad = settingProblem(&p, "trailing_text", "text after " MATCH_MOD_WORD "'s value");
        if (!bad) continue;
        rejectSettingsLine(r, s->word, b->line, &p, b->source);
        return -1;
    }
    return owner[0] != '\0';
}

static void keepSettingSelect(IniParse *r, const IniSection *s) {
    if (s->problems) return;
    int isPage = s->type == SECTION_SELECT_PAGE;
    SettingProblem p;
    char owner[INI_LINE_MAX];
    int matches = readSettingSelectMatch(r, s, owner);
    if (matches < 0) return;
    if (!growList((void **)&settingSelects, &settingSelectCapacity, settingSelectCount + 1, sizeof settingSelects[0])) {
        settingProblem(&p, "out_of_memory", "out of memory");
        rejectSettingsLine(r, s->word, s->line, &p, s->source);
        return;
    }
    SettingSelect *q = &settingSelects[settingSelectCount++];
    memset(q, 0, sizeof *q);
    snprintf(q->mod, sizeof q->mod, "%s", r->mod);
    snprintf(q->name, sizeof q->name, "%.*s", SETTING_NAME_MAX, s->name);
    snprintf(q->owner, sizeof q->owner, "%.*s", MOD_NAME_MAX - 1, owner);
    snprintf(q->source, sizeof q->source, "%s", s->source);
    q->isPage = isPage, q->line = s->line, q->in = r->sidecar;
    const ModSetting *own = isPage ? NULL : findDeclaredSetting(r->mod, s->name);
    q->ownAbove = isPage ? findModPage(r->mod, s->name) != NULL : own && !own->rejected;
    for (int i = matches; i < sidecarBlock.count; i++) {
        const BlockLine *b = &sidecarBlock.lines[i];
        SelectLine line;
        int bad = readSettingSelectLine(isPage, b, &line, &p);
        if (!bad && !growList((void **)&q->lines, &q->lineCapacity, q->lineCount + 1, sizeof q->lines[0])) bad = settingProblem(&p, "out_of_memory", "out of memory");
        if (bad) rejectSettingsLine(r, s->word, b->line, &p, b->source);
        else q->lines[q->lineCount++] = line;
    }
}

// ---- Laying the selects over what the mods declared ------------------------------------------------
static int settingSelectReaches(const SettingSelect *q, const char *mod) {
    if (!_stricmp(mod, COE5SE_MOD) || (q->owner[0] && _stricmp(q->owner, mod))) return 0;
    if (!_stricmp(mod, q->mod)) return q->ownAbove ? 2 : 0;
    return modEnabledByName(mod) && settingSelectRank(mod) <= q->rank;
}

static int findSelectTarget(const SettingSelect *q, SettingProblem *p, const char **cause) {
    int found = -1, several = 0, count = q->isPage ? modPageCount : settingCount;
    const char *what = q->isPage ? "page" : "setting";
    for (int i = 0; i < count; i++) {
        const char *name = q->isPage ? modPages[i].name : settings[i]->name, *mod = q->isPage ? modPages[i].mod : settings[i]->mod;
        if (_stricmp(name, q->name) || (!q->isPage && (!settings[i]->declared || settings[i]->rejected))) continue;
        int reaches = settingSelectReaches(q, mod);
        if (!reaches && modEnabledByName(mod) && settingSelectRank(mod) > q->rank && (!q->owner[0] || !_stricmp(q->owner, mod))) *cause = mod;
        if (reaches == 2) return i;
        if (!reaches) continue;
        several = found >= 0;
        found = i;
    }
    if (found >= 0) *cause = "";
    else if (q->owner[0] && _stricmp(q->owner, COE5SE_MOD) && !modEnabledByName(q->owner)) *cause = q->owner;
    if (several) settingProblem(p, "several_mods", "several mods have a %s called '%.32s', write on the next line: " MATCH_MOD_WORD " \"<mod>\"", what, q->name);
    else if (found < 0 && !_stricmp(q->owner, COE5SE_MOD)) settingProblem(p, "coe5se_setting", "CoE5SE's own settings can't change");
    else if (found < 0) settingProblem(p, "unknown_setting", "no %s %.32s in a mod before this one", what, q->name);
    return several ? -1 : found;
}

static int settingSelectLineRefused(const ModSetting *s, const SelectLine *l, SettingProblem *p) {
    int isChoice = s->optionCount > 0;
    if (l->key == INI_KEY_DEFAULT) {
        if (s->isKey) return settingProblem(p, "key_default", "default: a key's default can't change");
        if (l->quoted) return settingProblem(p, "quoted_number", "default is a number, without quotes");
        if (!isChoice) return checkSettingOnOffDefault(l->number, p);
        if (l->number >= 0 && l->number < s->optionCount) return 0;
        return settingProblem(p, "default_out_of_range", "default %d out of range (0 to %d)", l->number, s->optionCount - 1);
    }
    if (l->key == INI_KEY_TIP && isChoice) return settingProblem(p, "unknown_key", "choices use optiontip instead of tip");
    if (l->key != INI_KEY_OPTION && l->key != INI_KEY_OPTION_TIP) return 0;
    if (!isChoice) return settingProblem(p, "unknown_key", "%s is for a choice", l->word);
    if (l->option < s->optionCount) return 0;
    return settingProblem(p, "no_such_option", "%s %d: the choice has no option %d", l->word, l->option, l->option);
}

static int keepOwnSetting(ModSetting *s) {
    if (s->own) return 1;
    if (!(s->own = calloc(1, sizeof *s->own))) return 0;
    s->own->defaultValue = s->own->defaultBefore = s->defaultValue;
    memcpy(s->own->label, s->label, sizeof s->label);
    memcpy(s->own->tip, s->tip, sizeof s->tip);
    memcpy(s->own->options, s->options, sizeof s->options);
    memcpy(s->own->optionTips, s->optionTips, sizeof s->optionTips);
    return 1;
}

static void restoreOwnSetting(ModSetting *s) {
    s->own->defaultBefore = s->defaultValue;
    s->own->changed = 0;
    s->defaultValue = s->own->defaultValue;
    memcpy(s->label, s->own->label, sizeof s->label);
    memcpy(s->tip, s->own->tip, sizeof s->tip);
    memcpy(s->options, s->own->options, sizeof s->options);
    memcpy(s->optionTips, s->own->optionTips, sizeof s->optionTips);
}

static void applySettingSelectLine(ModSetting *s, const SelectLine *l) {
    if (l->key == INI_KEY_DEFAULT) s->defaultValue = l->number;
    else if (l->key == INI_KEY_LABEL) snprintf(s->label, sizeof s->label, "%.*s", SETTING_TEXT_MAX, l->text);
    else if (l->key == INI_KEY_TIP) snprintf(s->tip, sizeof s->tip, "%s", l->text);
    else if (l->key == INI_KEY_OPTION) snprintf(s->options[l->option], sizeof s->options[0], "%.*s", SETTING_TEXT_MAX, l->text);
    else snprintf(s->optionTips[l->option], sizeof s->optionTips[0], "%s", l->text);
    s->own->changed = 1;
}

static void listSettingSelectProblem(const SettingSelect *q, int line, const SettingProblem *p, const char *source, const char *cause) {
    if (cause[0]) {
        refuseSidecarLine(q->in, settingSelectWord(q->isPage), q->mod, p->reason, "line=%d cause=%s problem=%s text=%.150s", line, cause, p->text, source);
        return;
    }
    char text[sizeof badLines[0].text];
    snprintf(text, sizeof text, "line %d: %.127s", line, p->text);
    for (int i = 0; i < badLineCount; i++)
        if (badLines[i].line == line && !_stricmp(badLines[i].mod, q->mod) && strstr(badLines[i].text, text)) return;
    rejectSidecarLine(q->in, q->mod, settingSelectWord(q->isPage), line, p, source);
}

static void applySettingSelect(SettingSelect *q, int report) {
    SettingProblem p;
    const char *cause = "";
    int at = findSelectTarget(q, &p, &cause), changed = 0;
    if (at < 0) {
        if (report) listSettingSelectProblem(q, q->line, &p, q->source, cause);
        return;
    }
    for (int i = 0; i < q->lineCount; i++) {
        const SelectLine *l = &q->lines[i];
        if (q->isPage) {
            ModPage *page = &modPages[at];
            if (!page->ownLabel[0]) snprintf(page->ownLabel, sizeof page->ownLabel, "%s", page->label);
            snprintf(page->label, sizeof page->label, "%.*s", SETTING_TEXT_MAX, l->text);
            changed++;
        } else if (settingSelectLineRefused(settings[at], l, &p) || (!keepOwnSetting(settings[at]) && settingProblem(&p, "out_of_memory", "out of memory"))) {
            int isOwnError = !_stricmp(settings[at]->mod, q->mod) || !strcmp(p.reason, "quoted_number");
            if (report) listSettingSelectProblem(q, l->line, &p, l->source, isOwnError ? "" : settings[at]->mod);
        } else {
            applySettingSelectLine(settings[at], l);
            changed++;
        }
    }
    if (!report || q->logged) return;
    q->logged = 1;
    writeLog(q->isPage ? "setting_page_selected" : "setting_selected", "mod=%s setting_mod=%s name=%s line=%d changed=%d", q->mod,
             q->isPage ? modPages[at].mod : settings[at]->mod, q->name, q->line, changed);
}

static void applySettingSelects(int report) {
    int over = settingSelectCount;
    for (int i = 0; i < settingCount; i++)
        if (settings[i]->own) restoreOwnSetting(settings[i]), over++;
    for (int i = 0; i < modPageCount; i++)
        if (modPages[i].ownLabel[0]) {
            memcpy(modPages[i].label, modPages[i].ownLabel, sizeof modPages[i].label);
            modPages[i].ownLabel[0] = '\0', over++;
        }
    if (!over) return;
    for (int i = 0; i < settingSelectCount; i++) settingSelects[i].rank = settingSelectRank(settingSelects[i].mod);
    for (int i = 1; i < settingSelectCount; i++)
        for (int k = i; k > 0 && settingSelects[k - 1].rank > settingSelects[k].rank; k--) {
            SettingSelect later = settingSelects[k - 1];
            settingSelects[k - 1] = settingSelects[k], settingSelects[k] = later;
        }
    for (int i = 0; i < settingSelectCount; i++)
        if (modEnabledByName(settingSelects[i].mod)) applySettingSelect(&settingSelects[i], report);
    for (int i = 0; i < settingCount; i++) {
        ModSetting *s = settings[i];
        if (!s->own) continue;
        if (s->defaultValue != s->own->defaultBefore) {
            s->value = loadValue(s);
            if (!startupFinished) s->launchValue = s->promptedValue = s->value;
        }
        if (!s->own->changed) dropOwnSetting(s);
    }
    refreshSettingReads();
}
