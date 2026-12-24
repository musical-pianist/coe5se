// @platform-split top_bar_income: Windows only; Mac's top bar income calls weren't looked up

static const int TOP_BAR_INCOME_RESOURCES[] = {0, 1, 3, 2, 6, 12, 4, 5, 13};
#define TOP_BAR_INCOME_CALL_COUNT ((int)(sizeof TOP_BAR_INCOME_RESOURCES / sizeof TOP_BAR_INCOME_RESOURCES[0]))
#define CALL_SIZE 5

static UNUSED int siteCallCount(const unsigned *calls) {
    int count = 0;
    while (count < MAX_SITE_CALLS && calls[count]) count++;
    return count;
}

static UNUSED int topBarIncomeResourceIn(const unsigned *calls, uintptr_t returnTo, uintptr_t base) {
    int count = siteCallCount(calls);
    if (count != TOP_BAR_INCOME_CALL_COUNT) return -1;
    for (int i = 0; i < count; i++)
        if (returnTo == base + calls[i] + CALL_SIZE) return TOP_BAR_INCOME_RESOURCES[i];
    return -1;
}

static UNUSED int topBarIncomeResource(uintptr_t returnTo, uintptr_t base) {
    return topBarIncomeResourceIn(SITES[SITE_TOP_BAR_INCOME_DRAW].rvas, returnTo, base);
}

static UNUSED int topBarIncomeAsGame(int player, int resource, int income) {
    (void)player, (void)resource;
    return income;
}

#ifndef __aarch64__
static void (*nextTopBar)(int, int);
static u64 (*nextTopBarIncomeDraw)(int, float, float, float, const char *, int, int);
static int topBarPlayer = -1;

static void noteTopBarPlayer(int player, int flag) {
    int outer = topBarPlayer;
    topBarPlayer = player;
    nextTopBar(player, flag);
    topBarPlayer = outer;
}

static u64 drawTopBarIncome(int id, float x, float y, float size, const char *format, int stock, int income) {
    uintptr_t returnTo = *(const uintptr_t *)(siteCallerSp(SITE_TOP_BAR_INCOME_DRAW) - sizeof(uintptr_t));
    int resource = topBarIncomeResource(returnTo, (uintptr_t)gameBase);
    int drawn = income;
    if (resource >= 0 && topBarPlayer >= 0 && siteInstalled[SITE_TOP_BAR_INCOME])
        drawn = ((int (*)(int, int, int))siteEntry(SITE_TOP_BAR_INCOME, (void *)topBarIncomeAsGame))(topBarPlayer, resource, income);
    return ((u64 (*)(int, float, float, float, const char *, ...))nextTopBarIncomeDraw)(id, x, y, size, format, stock, drawn);
}

static int installTopBarIncomeDraws(void) {
    static int done;
    if (done) return done > 0;
    int calls = siteCallCount(SITES[SITE_TOP_BAR_INCOME_DRAW].rvas);
    if (calls != TOP_BAR_INCOME_CALL_COUNT) {
        done = -1;
        writeLog("top_bar_income_installed", "bar=0 draws=0 calls=%d expected=%d", calls, TOP_BAR_INCOME_CALL_COUNT);
        return 0;
    }
    char owner[64];
    moduleFileName((void *)drawTopBarIncome, owner, sizeof owner);
    const WrapPlace outermost = {.priority = WRAP_PRIORITY_DEFAULT, .layer = WRAP_LAYER_OUTERMOST};
    int bar = insertWrap(SITE_TOP_BAR, (void *)noteTopBarPlayer, (void **)&nextTopBar, outermost, owner, NULL);
    int draws = bar && insertWrap(SITE_TOP_BAR_INCOME_DRAW, (void *)drawTopBarIncome, (void **)&nextTopBarIncomeDraw, outermost, owner, NULL);
    done = bar && draws ? 1 : -1;
    writeLog("top_bar_income_installed", "bar=%d draws=%d calls=%d", bar, draws, calls);
    return done > 0;
}
#endif
