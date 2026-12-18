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
static int alsaiconwidth = 0;
static int alsaiconheight = 0;
#else
static char alsatext[8];
#endif // BAR_ALSAICON_PATCH

void init_alsa() {
	if (mixer) return;
	int err;
	if ((err = snd_mixer_open(&mixer, 0)) < 0 ||
		(err = snd_mixer_attach(mixer, alsamixer_device)) < 0 ||
		(err = snd_mixer_selem_register(mixer, NULL, NULL)) < 0 ||
		(err = snd_mixer_load(mixer)) < 0) {
		fprintf(stderr, "ALSA mixer \"%s\" setup failed: %s\n",
						alsamixer_device,
						snd_strerror(err));
		alsa_exit();
		return;
	}
	else {
		snd_mixer_selem_id_t *id;
		snd_mixer_selem_id_alloca(&id);
		snd_mixer_selem_id_set_index(id, 0);
		snd_mixer_selem_id_set_name(id, alsacontrol_name);

		elem = snd_mixer_find_selem(mixer, id);
		if (!elem) {
			fprintf(stderr, "Mixer control \"%s\" not found\n", alsacontrol_name);
			alsa_exit();
		}
	}
#if BAR_ALSAICON_PATCH
	setalsaicon();
#else
	update_alsatext();
#endif // BAR_ALSAICON_PATCH
	drawbars();
}

void alsa_exit() {
#if BAR_ALSAICON_PATCH
	if (alsaicon != None)
		iconloader_free(alsaicon);
	alsaicon = None;
#endif // BAR_ALSAICON_PATCH
	if (!mixer)
		return;
	snd_mixer_close(mixer);
	elem = NULL;
	mixer = NULL;
}

#if BAR_ALSAICON_PATCH
void setalsaicon() {
	if (alsaicon != None)
		iconloader_free(alsaicon);
	unsigned int picw, pich;
	if (!mixer || alsamax == alsamin) {
		alsaicon = iconloader_loadfromfile(alsaiconerror, ICONSIZE, &picw, &pich);
	}
	else {
		const int pct = (int)((alsavol-alsamin)*100/(alsamax-alsamin));
		if (!alsamuted)
			alsaicon = iconloader_loadfromfile(alsaiconmuted, ICONSIZE, &picw, &pich);
		else if (pct < 40)
			alsaicon = iconloader_loadfromfile(alsaiconlow, ICONSIZE, &picw, &pich);
		else if (pct < 70)
			alsaicon = iconloader_loadfromfile(alsaiconmed, ICONSIZE, &picw, &pich);
		else
			alsaicon = iconloader_loadfromfile(alsaiconhigh, ICONSIZE, &picw, &pich);
	}
	alsaiconwidth = (int)picw;
	alsaiconheight = (int)pich;
}
int width_alsabar(Bar *bar, BarArg *a) {
	return alsaiconwidth;
}
#else
void update_alsatext() {
	if (!mixer) {
		snprintf(alsatext, sizeof(alsatext), "???");
		return;
	}

	int err = snd_mixer_selem_get_playback_volume_range(elem, &alsamin, &alsamax);
	if (err < 0) {
		fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
		alsa_exit();
		return;
	}
	err = snd_mixer_selem_get_playback_volume(elem,
																						SND_MIXER_SCHN_FRONT_LEFT,
																						&alsavol);
	if (err < 0) {
		fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
		alsa_exit();
		return;
	}
	const int pct = (int)((alsavol-alsamin)*100/(alsamax-alsamin));
	snprintf(alsatext, sizeof(alsatext), "%d%%", pct);
}
int width_alsabar(Bar *bar, BarArg *a) {
	return TEXTWM(alsatext);
}
#endif // BAR_ALSAICON_PATCH

int draw_alsabar(Bar *bar, BarArg *a) {
#if BAR_ALSASLIDER_PATCH
	alsaslider_x = a->x;
	alsaslider_y = a->y+a->h;
#endif // BAR_ALSASLIDER_PATCH

#if BAR_ALSAICON_PATCH
	if (alsaicon == None)
		return 0;
	XRenderComposite(drw->dpy, PictOpOver, alsaicon, None, drw->picture, 0, 0, 0, 0, a->x, (a->h - alsaiconheight) / 2, a->w, a->h);
	return alsaiconwidth + ICONSPACING;
#else
	update_alsatext();
	return drw_text(drw, a->x, a->y, a->w, a->h, lrpad / 2, alsatext, 0, True);
#endif // BAR_ALSAICON_PATCH
}

int click_alsabar(Bar *bar, Arg *arg, BarArg *a) {
	init_alsa();
	return ClkAlsaButton;
}

#if BAR_ALSASLIDER_PATCH
void launch_alsa_slider(const Arg *arg) {
	if (!mixer)
		return;
	const int x = alsaslider_x;
	const int y = alsaslider_y;

	/* assuming front-left matches any others for mute and volume */
	/* set mute to negative if we can't get it or some error */
	if (!snd_mixer_selem_has_playback_switch(elem) ||
			snd_mixer_selem_get_playback_switch(elem,
																					SND_MIXER_SCHN_FRONT_LEFT,
																					&alsamuted) < 0)
		alsamuted = -1;
	int err = snd_mixer_selem_get_playback_volume_range(elem, &alsamin, &alsamax);
	if (err < 0) {
		fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
		alsa_exit();
		return;
	}
	if (alsamax==alsamin) {
		fprintf(stderr, "Could not determine a usable volume range\n");
		alsa_exit();
		return;
	}
	err = snd_mixer_selem_get_playback_volume(elem,
																						SND_MIXER_SCHN_FRONT_LEFT,
																						&alsavol);
	if (err < 0) {
		fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
		alsa_exit();
		return;
	}
	#if BAR_ALSAICON_PATCH
	setalsaicon();
	#else
	update_alsatext();
	#endif // BAR_ALSAICON_PATCH
	drawbars();
	slider_callback.chkbox_fn = &alsa_togglemute;
	slider_callback.val_fn = &alsa_slidervolchange;
	run_slider(x, y, alsavol, alsamin, alsamax, alsamuted);
}

int alsa_togglemute() {
	if (alsamuted >= 0) {
		alsamuted = !alsamuted;
		const int err = snd_mixer_selem_set_playback_switch_all(elem, alsamuted);
		if (err < 0) {
			fprintf(stderr, "ALSA mixer operation failed: %s\n", snd_strerror(err));
			alsamuted = -1;
		}
		#if BAR_ALSAICON_PATCH
		setalsaicon();
		drawbars();
		#endif // BAR_ALSAICON_PATCH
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
	#if BAR_ALSAICON_PATCH
	setalsaicon();
	drawbars();
	#else
	update_alsatext();
	drawbars();
	#endif // BAR_ALSAICON_PATCH
	return 0;
}
#endif // BAR_ALSASLIDER_PATCH
