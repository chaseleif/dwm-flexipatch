#include <alsa/asoundlib.h>
#if BAR_ALSAICON_PATCH
#include <Imlib2.h>
#endif // BAR_ALSAICON_PATCH

static void init_alsa();
static void alsa_exit();
#if BAR_ALSAICON_PATCH
void setalsaicon();
#else
static void update_alsatext();
#endif // BAR_ALSAICON_PATCH
static int width_alsabar(Bar *bar, BarArg *a);
static int draw_alsabar(Bar *bar, BarArg *a);
static int click_alsabar(Bar *bar, Arg *arg, BarArg *a);
#if BAR_ALSASLIDER_PATCH
static void launch_alsa_slider(const Arg *arg);
static int alsa_togglemute();
static int alsa_slidervolchange(long volume);
#endif // BAR_ALSASLIDER_PATCH
