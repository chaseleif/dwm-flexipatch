#if BAR_XLOCKTOGGLEICON_PATCH
static void freexlocktoggleicon();
static void setxlocktoggleicon();
#else
static void update_xlocktoggletext();
#endif // BAR_XLOCKTOGGLEICON_PATCH
static int width_xlocktogglebar(Bar *bar, BarArg *a);
static int draw_xlocktogglebar(Bar *bar, BarArg *a);
static int click_xlocktogglebar(Bar *bar, Arg *arg, BarArg *a);
static void toggle_xlock(const Arg *arg);
