#include <X11/extensions/Xrandr.h>

static void free_brightness();
static void cleanup_brightness();
static int set_brightnessbar();
static void updatebrightnessbar();
static int width_brightnessbar(Bar *bar, BarArg *a);
static int draw_brightnessbar(Bar *bar, BarArg *a);
static int click_brightnessbar(Bar *bar, Arg *arg, BarArg *a);
#if BAR_BRIGHTNESSSLIDER_PATCH
static void launch_brightness_slider(const Arg *arg);
static int brightness_changed(long previousbrightness);
#endif // BAR_BRIGHTNESSSLIDER_PATCH
static int getsetbrightness(long brightness);
