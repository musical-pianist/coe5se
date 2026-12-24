// @platform-split watched_battle_reports: Windows turns off each test's jump, Mac its compare with 0 (clang made each jump a cset)
#pragma once

#define WATCHED_REPORTS_SETTING "watched_battle_reports"
#define WATCHED_REPORTS_DEFAULT 0

#ifdef __APPLE__
#define WATCHED_REPORT_SHORT CODE_TOGGLE_CMP_ZERO_TO_CMN_ONE
#define WATCHED_REPORT_LONG  CODE_TOGGLE_CMP_ZERO_TO_CMN_ONE
#else
#define WATCHED_REPORT_SHORT CODE_TOGGLE_JCC8_NEVER
#define WATCHED_REPORT_LONG  CODE_TOGGLE_JCC32_NEVER
#endif

static CodeToggle watchedReportTests[] = {
    {.owner = WATCHED_REPORTS_SETTING, .rva = RVA_FIGHT_REPLAY_REPORTS_TEST,   .kind = WATCHED_REPORT_SHORT},
    {.owner = WATCHED_REPORTS_SETTING, .rva = RVA_FIGHT_STATS_REPORTS_TEST,    .kind = WATCHED_REPORT_LONG},
    {.owner = WATCHED_REPORTS_SETTING, .rva = RVA_FIGHT_MESSAGES_REPORTS_TEST, .kind = WATCHED_REPORT_LONG},
};
#define WATCHED_REPORT_TESTS ((int)(sizeof watchedReportTests / sizeof watchedReportTests[0]))
static int watchedReportsFailed;

static int watchedReportsOn(void) {
    finishReading();
    const ModSetting *set = findDeclaredSetting(COE5SE_MOD, WATCHED_REPORTS_SETTING);
    return set ? settingValueNow(set) != 0 : WATCHED_REPORTS_DEFAULT;
}

static void switchWatchedReports(int want) {
    int changed = 0, refused = 0;
    for (int i = 0; i < WATCHED_REPORT_TESTS; i++) {
        int was = watchedReportTests[i].applied;
        if (switchCodeToggle(&watchedReportTests[i], want)) refused++;
        changed += was != watchedReportTests[i].applied;
    }
    if (refused) {
        watchedReportsFailed = 1;
        for (int i = 0; i < WATCHED_REPORT_TESTS; i++) switchCodeToggle(&watchedReportTests[i], 0);
    }
    if (changed || refused) writeResultLog(!refused, "watched_battle_reports_switched", "on=%d changed=%d refused=%d", want, changed, refused);
}

static void watchedReportsFightsBegin(const CallInfo *call) {
    (void)call;
    if (!watchedReportsFailed) switchWatchedReports(watchedReportsOn());
}

static void watchedBattleReportsInit(void) {
    int tests = 0;
    for (int i = 0; i < WATCHED_REPORT_TESTS; i++) tests += prepareCodeToggle(&watchedReportTests[i]);
    int fights = tests == WATCHED_REPORT_TESTS && apiObserve(SITE_DO_ALL_FIGHTS, watchedReportsFightsBegin, NULL);
    writeResultLog(fights, "watched_battle_reports_installed", "tests=%d of %d fights=%d", tests, WATCHED_REPORT_TESTS, fights);
}
