static void exitdwm(const Arg *arg);

#if BAR_SESSION_PATCH || BAR_SESSIONICON_PATCH
static int width_sessionbar(Bar *bar, BarArg *a);
static int draw_sessionbar(Bar *bar, BarArg *a);
static int click_sessionbar(Bar *bar, Arg *arg, BarArg *a);
#endif // BAR_SESSION_PATCH | BAR_SESSIONICON_PATCH
#if BAR_SESSIONICON_PATCH
static void freesessionicon();
static void setsessionicon();
#endif // BAR_SESSIONICON_PATCH
