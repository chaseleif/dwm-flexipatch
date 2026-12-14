#include <alsa/asoundlib.h>
#if BAR_ALSAICON_PATCH
#include <Imlib2.h>
#endif // BAR_ALSAICON_PATCH

static void init_alsa();
static void alsa_exit();
static int width_alsabar(Bar *bar, BarArg *a);
static int draw_alsabar(Bar *bar, BarArg *a);
#if BAR_ALSABUTTON_PATCH
static int click_alsabar(Bar *bar, Arg *arg, BarArg *a);
#endif // BAR_ALSABUTTON_PATCH
#if BAR_ALSAICON_PATCH
void setalsaicon();
#else
static void update_alsatext();
#endif // BAR_ALSAICON_PATCH

static snd_mixer_elem_t *find_master(snd_mixer_t **mixer,
                                      const char *mixer_device,
                                      const char *control_name);
static long slider_value(int y, int top, int height, long min, long max);
static void run_slider(int x, int y, long vol, long min, long max, int muted);
static void launch_alsa_slider(const Arg *arg);
