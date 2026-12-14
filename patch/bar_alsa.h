#include <alsa/asoundlib.h>
#if BAR_ALSAICON_PATCH
#include <Imlib2.h>
#endif // BAR_ALSAICON_PATCH

static void alsa_init();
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

/* We attach to ALSA's default device when we use "default".
 * The command `amixer scontrols` shows the available simple mixer controls.
 * This assumes that the command `amixer get Master` returns the correct volume.
 * If you're using Pulse then it may (should?) work to use "pulse".
 * You can try `amixer -D pulse get Master` or `amixer -D pulse scontrols`.
 * You can get a list of devices with `aplay -l`
 */

/* An example with my system, steps within phases: */
/* Default sink:
 * I use ALSA with Pulse, the speakers are plugged into a 3.5mm headphone jack.
 * `pactl` is used to issue control commands to the PulseAudio sound server.
 * run the command `pactl get-default-sink` to see the default sink.
 * `pactl list short sinks` shows device *3* as
 * alsa_output.usb-Generic_USB_Audio-00.HiFi__Headphones__sink
 * If the default sink is different (for what *you* should have), fix it:
 * `sink="alsa_output.usb-Generic_USB_Audio-00.HiFi__Headphones__sink"`
 * `pactl set-default-sink "$sink"`
 * confirm by running again: `pactl get-default-sink`
 */
/* Simple mixer controls:
 * There may be no `Master` control, to list the controls available:
 * `amixer scontrols` or `amixer -c 3 scontrols` or `amixer -D pulse scontrols`
 * To show contents of all mixer simple controls (default amixer command)
 * `amixer -c 3 scontents` shows PCM,0 PCM,1 PCM,2 Line,0 Mic,0 'Analog In',0
 * The volume of PCM,{0,1,2} were originally around ~70%
 * This volume was different than the Master control (audio was working),
 * I first lowered my master volume since I was playing audio
 * `amixer -D pulse set Master 50%`
 * (for me equivalent to: `amixer set Master 50%`)
 * then I raised hw:3 volume from 70% to 100% in steps
 * `amixer -c 3 set PCM 80%`
 * `amixer -c 3 set PCM 100%`
 * Now `amixer -c3` (show contents of hw3) says 100% volume
 * Pulse is my interface, the actual hw from ALSA is at max volume.
 * `amixer get Master` or `amixer -D pulse get Master` show 50%
 * I can raise the volume through the default Master or by specifying pulse
 * `amixer set Master 60%` or `amixer -D pulse set Master 60%`
 * Now that that is all settled, we can easily get and set the volume level.
 */

/* for me:
 * mixer_device is either "default" or "pulse" control_name is "Master"
 * (I set mixer_device="hw:3" and control_name "PCM" to 100%)
 */
