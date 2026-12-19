static snd_mixer_t *mixer = NULL;
static snd_mixer_elem_t *elem = NULL;
static long alsavol = -1;
static long alsamax = -1;
static long alsamin = -1;
static int alsamuted = -1;
#if BAR_ALSASLIDER_PATCH
/* x,y of bar icon/text, set in draw_alsabar, used by button for slider */
static int alsaslider_x = 0;
static int alsaslider_y = 0;
#endif // BAR_ALSASLIDER_PATCH
#if BAR_ALSAICON_PATCH
static Picture alsaicon = None;
static const char *alsaiconfile = NULL;
static int alsaiconwidth = 0;
static int alsaiconheight = 0;
#else
static char alsatext[16] = "alsa";
static int alsatext_int = 200;
#endif // BAR_ALSAICON_PATCH
/* retry to init the bar:
we try to init the alsabar icon/text in dwm.c before run()
this will work in some systems but others may not be able to init yet
we can set a count of times to retry the connection to set bar text/icon
In the draw function:
	if the values are not set (alsatext_int==200 or alsaiconfile==erroricon)
	and
	if the number of retries is positive
		then we decrement the retry count and attempt init again
I didn't need this on my desktop, I needed 2 reiries on my laptop.
If it inits before run() in dwm then this doesn't affect anything.
Once it has been set this does nothing.
*/
static int alsaretriesleft = 5;

void open_alsa() {
	if (mixer)
		close_alsa();
	int err;
	if ((err = snd_mixer_open(&mixer, 0)) < 0 ||
		(err = snd_mixer_attach(mixer, alsamixer_device)) < 0 ||
		(err = snd_mixer_selem_register(mixer, NULL, NULL)) < 0 ||
		(err = snd_mixer_load(mixer)) < 0) {
		fprintf(stderr, "ALSA mixer \"%s\" setup failed: %s\n",
						alsamixer_device,
						snd_strerror(err));
		close_alsa();
		return;
	}
	snd_mixer_selem_id_t *id;
	snd_mixer_selem_id_alloca(&id);
	snd_mixer_selem_id_set_index(id, 0);
	snd_mixer_selem_id_set_name(id, alsacontrol_name);

	elem = snd_mixer_find_selem(mixer, id);
	if (!elem) {
		fprintf(stderr, "Mixer control \"%s\" not found\n", alsacontrol_name);
		close_alsa();
		return;
	}

	/* assuming front-left matches any others for mute and volume */
	/* set mute to negative if we can't get it or some error */
	if (!snd_mixer_selem_has_playback_switch(elem) ||
			snd_mixer_selem_get_playback_switch(elem,
																					SND_MIXER_SCHN_FRONT_LEFT,
																					&alsamuted) < 0)
		alsamuted = -1;
	err = snd_mixer_selem_get_playback_volume_range(elem, &alsamin, &alsamax);
	if (err < 0) {
		fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
		close_alsa();
		return;
	}
	if (alsamax==alsamin) {
		fprintf(stderr, "Could not determine a usable volume range\n");
		close_alsa();
		return;
	}

	err = snd_mixer_selem_get_playback_volume(elem,
																						SND_MIXER_SCHN_FRONT_LEFT,
																						&alsavol);
	if (err < 0) {
		fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
		close_alsa();
		return;
	}
}

int set_alsabar() {
#if BAR_ALSAICON_PATCH
	const char *loadiconfile;
	unsigned int picw, pich;
	if (alsamax == alsamin)
		loadiconfile = alsaiconerror;
	else if (!alsamuted)
		loadiconfile = alsaiconmuted;
	else {
		const int pct = (int)((alsavol-alsamin)*100/(alsamax-alsamin));
		if (pct < 40)
			loadiconfile = alsaiconlow;
		else if (pct < 70)
			loadiconfile = alsaiconmed;
		else
			loadiconfile = alsaiconhigh;
	}

	if (loadiconfile == alsaiconfile)
		return 1;

	if (alsaiconfile)
		free_icon(alsaicon);

	alsaiconfile = loadiconfile;
	alsaicon = get_fileicon(loadiconfile, &picw, &pich);
	alsaiconwidth = (int)picw;
	alsaiconheight = (int)pich;
#else
	if (alsamax == alsamin)
		return 1;

	const int pct = (int)((alsavol-alsamin)*100/(alsamax-alsamin));
	if (alsamuted) {
		if (pct == alsatext_int)
			return 1;
		alsatext_int = pct;
		snprintf(alsatext, sizeof(alsatext), "%d%%", pct);
	}
	else {
		if (pct * -1 == alsatext_int)
			return 1;
		alsatext_int = pct * -1;
		snprintf(alsatext, sizeof(alsatext), "(%d%%)", pct);
	}
#endif // BAR_ALSAICON_PATCH
	return 0;
}

void close_alsa() {
	if (!mixer)
		return;
	snd_mixer_close(mixer);
	elem = NULL;
	mixer = NULL;
}

void free_alsabar() {
	close_alsa();
#if BAR_ALSAICON_PATCH
	if (alsaicon == None)
		return;

	free_icon(alsaicon);
	alsaicon = None;
	alsaiconfile = NULL;
	alsaiconwidth = 0;
#endif // BAR_ALSAICON_PATCH
}

void update_alsabar() {
	if (!set_alsabar())
		drawbars();
}

int width_alsabar(Bar *bar, BarArg *a) {
#if BAR_ALSAICON_PATCH
	return alsaiconwidth;
#else
	return TEXTWM(alsatext);
#endif // BAR_ALSAICON_PATCH
}

int draw_alsabar(Bar *bar, BarArg *a) {
#if BAR_ALSASLIDER_PATCH
	alsaslider_x = a->x;
	alsaslider_y = a->y+a->h;
#endif // BAR_ALSASLIDER_PATCH

#if BAR_ALSAICON_PATCH
	if (alsaiconfile == alsaiconerror && alsaretriesleft > 0) {
		--alsaretriesleft;
		open_alsa();
		set_alsabar();
		close_alsa();
	}
	if (alsaicon == None)
		return alsaiconwidth;
	draw_icon(drw, a->x, (a->h - alsaiconheight) / 2, a->w, a->h, alsaicon);
	return alsaiconwidth + ICONSPACING;
#else
	if (alsatext_int == 200 && alsaretriesleft > 0) {
		--alsaretriesleft;
		open_alsa();
		set_alsabar();
		close_alsa();
	}
	return drw_text(drw, a->x, a->y, a->w, a->h, lrpad / 2, alsatext, 0, True);
#endif // BAR_ALSAICON_PATCH
}

int click_alsabar(Bar *bar, Arg *arg, BarArg *a) {
#if BAR_ALSAICON_PATCH
	if (alsaiconfile == alsaiconerror) {
		open_alsa();
		update_alsabar();
		close_alsa();
	}
#else
	if (alsatext_int == 200) {
		open_alsa();
		update_alsabar();
		close_alsa();
	}
#endif // BAR_ALSAICON_PATCH
	return ClkAlsa;
}

#if BAR_ALSASLIDER_PATCH
void launch_alsa_slider(const Arg *arg) {
	open_alsa();
	if (!mixer)
		return;

	update_alsabar();

	const int x = alsaslider_x;
	const int y = alsaslider_y;

	slider_callback.chkbox_fn = &alsa_togglemute;
	slider_callback.val_fn = &alsa_slidervolchange;
	run_slider(x, y, alsavol, alsamin, alsamax, alsamuted);
	close_alsa();
}

int alsa_togglemute() {
	if (alsamuted >= 0) {
		alsamuted = !alsamuted;
		const int err = snd_mixer_selem_set_playback_switch_all(elem, alsamuted);
		if (err < 0) {
			fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
			alsamuted = -1;
		}
		update_alsabar();
	}
	return alsamuted;
}

int alsa_slidervolchange(long volume) {
	const int err = snd_mixer_selem_set_playback_volume_all(elem, volume);
	if (err < 0) {
		fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
		return 1;
	}
	alsavol = volume;
	update_alsabar();
	return 0;
}
#endif // BAR_ALSASLIDER_PATCH
