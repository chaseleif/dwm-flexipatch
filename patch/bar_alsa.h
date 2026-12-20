#include <alsa/asoundlib.h>
#if BAR_ALSAICON_PATCH
#include <Imlib2.h>
#endif // BAR_ALSAICON_PATCH

static void open_alsa();
static int set_alsabar();
static void close_alsa();
static void free_alsabar();
static void update_alsabar();
static int width_alsabar(Bar *bar, BarArg *a);
static int draw_alsabar(Bar *bar, BarArg *a);
static int click_alsabar(Bar *bar, Arg *arg, BarArg *a);
#if BAR_ALSASLIDER_PATCH
static void launch_alsa_slider(const Arg *arg);
static int alsa_togglemute();
static int alsa_volchanged(long previousvolume);
#endif // BAR_ALSASLIDER_PATCH
