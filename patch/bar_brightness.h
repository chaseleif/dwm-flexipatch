#include <X11/extensions/Xrandr.h>

#if BAR_BRIGHTNESSICON_PATCH
void setbrightnessicon();
#else
void update_brightnesstext();
#endif // BAR_BRIGHTNESSICON_PATCH
int width_brightnessbar(Bar *bar, BarArg *a);
int draw_brightnessbar(Bar *bar, BarArg *a);
int click_brightnessbar(Bar *bar, Arg *arg, BarArg *a);
static void getbrightness();
static int setbrightness(long brightness);
#if BAR_BRIGHTNESSSLIDER_PATCH
void launch_brightness_slider(const Arg *arg);
#endif // BAR_BRIGHTNESSSLIDER_PATCH
