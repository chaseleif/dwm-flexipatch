static int pctbrightness = -1;
static long maxbrightness = -1;
static long minbrightness = -1;
static XRRScreenResources *brightnessres = NULL;

#if BAR_BRIGHTNESSSLIDER_PATCH
static int brightness_x = 0;
static int brightness_y = 0;
#endif // BAR_BRIGHTNESSSLIDER_PATCH
#if BAR_BRIGHTNESSICON_PATCH
static Picture brightnessicon = None;
static const char *brightnessiconfile = NULL;
static int brightnessiconwidth = 0;
static int brightnessiconheight = 0;
#else
static char brightnesstext[5] = "???";
static int brightnesstext_int = -1;
#endif // BAR_BRIGHTNESSICON_PATCH
static int brightnessretriesleft = 5;

void free_brightness() {
	if (brightnessres)
		XRRFreeScreenResources(brightnessres);
	brightnessres = NULL;
}

void getbrightness() {
	brightnessres = XRRGetScreenResourcesCurrent(dpy, root);
	if (!brightnessres)
		return;

	Atom backlight = XInternAtom(dpy, "Backlight", True);
	if (backlight != None) {
		for (int i = 0; i < brightnessres->noutput; ++i) {
			RROutput output = brightnessres->outputs[i];
			XRROutputInfo *oi = XRRGetOutputInfo(dpy, brightnessres, output);
			if (!oi)
				continue;
			if (oi->connection != RR_Connected) {
				XRRFreeOutputInfo(oi);
				continue;
			}

			Atom *props = NULL;
			int nprops = 0, has_backlight = 0;
			props = XRRListOutputProperties(dpy, output, &nprops);
			if (props) {
				for (int j = 0; j < nprops; ++j) {
					if (props[j] == backlight) {
						has_backlight = 1;
						break;
					}
				}
				XFree(props);
			}
			if (!has_backlight) {
				XRRFreeOutputInfo(oi);
				continue;
			}

			XRRPropertyInfo *pi = XRRQueryOutputProperty(dpy, output, backlight);
			if (!pi) {
				XRRFreeOutputInfo(oi);
				continue;
			}

			Atom actual_type;
			int actual_format;
			unsigned long nitems, bytes_after;
			unsigned char *data = NULL;

			if (XRRGetOutputProperty(dpy, output, backlight, 0, 4, False, False,
																AnyPropertyType, &actual_type, &actual_format,
																&nitems, &bytes_after, &data) != Success ||
					actual_format != 32 ||
					nitems < 1) {
				fprintf(stderr, "getbrightness: Couldn\'t read Backlight property\n");
				if (data)
					XFree(data);
				XFree(pi);
				XRRFreeOutputInfo(oi);
				continue;
			}

			minbrightness = pi->range && pi->num_values >= 2 ? pi->values[0] : 0;
			maxbrightness = pi->range && pi->num_values >= 2 ? pi->values[1] : 100;
			pctbrightness = *(long*)data;

			pctbrightness = (int)(0.5f + 100.0f * ((float)pctbrightness - minbrightness) / (maxbrightness - minbrightness));
			XFree(data);
			XFree(pi);
			XRRFreeOutputInfo(oi);
			return;
		}
	}
	for (int i=0;i<brightnessres->ncrtc;++i) {
		RRCrtc crtc = brightnessres->crtcs[i];
		XRRCrtcInfo *info = XRRGetCrtcInfo(dpy, brightnessres, crtc);
		if (!info)
			continue;
		if (info->mode != None) {
			const int size = XRRGetCrtcGammaSize(dpy, crtc);
			if (size <= 0) {
				XRRFreeCrtcInfo(info);
				continue;
			}

			XRRCrtcGamma *g = XRRGetCrtcGamma(dpy, crtc);
			if (g) {
				if (g->size > 0) {
					minbrightness = 0;
					maxbrightness = 100;
					pctbrightness = (int)(0.5f + 100.0f * g->red[g->size-1] / 65535.0f);
					XRRFreeGamma(g);
					XRRFreeCrtcInfo(info);
					return;
				}
				XRRFreeGamma(g);
			}
		}
		XRRFreeCrtcInfo(info);
	}
	fprintf(stderr, "getbrightness: unable to determine brightness\n");
}

int set_brightnessbar() {
#if BAR_BRIGHTNESSICON_PATCH
	const char *loadiconfile = NULL;
	unsigned int picw, pich;
	if (pctbrightness < 0)
		loadiconfile = brightnessiconerror;
	else if (pctbrightness < 70)
		loadiconfile = brightnessiconmed;
	else
		loadiconfile = brightnessiconhigh;

	if (loadiconfile == brightnessiconfile)
		return 1;

	if (brightnessicon)
		free_icon(brightnessicon);

	brightnessiconfile = loadiconfile;
	brightnessicon = get_fileicon(loadiconfile, &picw, &pich);
	brightnessiconwidth = (int)picw;
	brightnessiconheight = (int)pich;
#else
	if (pctbrightness == brightnesstext_int)
		return 1;
	brightnesstext_int = pctbrightness;
	snprintf(brightnesstext, sizeof(brightnesstext), "%d%%", pctbrightness);
#endif // BAR_BRIGHTNESSICON_PATCH
	return 0;
}

void update_brightnessbar() {
	if (!set_brightnessbar())
		drawbars();
}

int width_brightnessbar(Bar *bar, BarArg *a) {
#if BAR_BRIGHTNESSICON_PATCH
	return brightnessiconwidth;
#else
	return TEXTWM(brightnesstext);
#endif // BAR_BRIGHTNESSICON_PATCH
}

int draw_brightnessbar(Bar *bar, BarArg *a) {
#if BAR_BRIGHTNESSSLIDER_PATCH
	brightness_x = a->x;
	brightness_y = a->y+a->h;
#endif // BAR_BRIGHTNESSSLIDER_PATCH

#if BAR_BRIGHTNESSICON_PATCH
	if (brightnessicon == None) {
		getbrightness();
		free_brightness();
		set_brightnessbar();
	}
	else if (brightnessiconfile == brightnessiconerror && brightnessretriesleft > 0) {
		--brightnessretriesleft;
		getbrightness();
		free_brightness();
		set_brightnessbar();
	}
	draw_icon(drw, a->x, (a->h - brightnessiconheight) / 2, a->w, a->h, brightnessicon);
	return brightnessiconwidth + ICONSPACING;
#else
	if (brightnesstext_int < 0 && brightnessretriesleft > 0) {
		--brightnessretriesleft;
		getbrightness();
		free_brightness();
		set_brightnessbar();
	}
	return drw_text(drw, a->x, a->y, a->w, a->h, lrpad / 2, brightnesstext, 0, True);
#endif // BAR_BRIGHTNESSICON_PATCH
}

int click_brightnessbar(Bar *bar, Arg *arg, BarArg *a) {
	return ClkBrightness;
}

#if BAR_BRIGHTNESSSLIDER_PATCH
void launch_brightness_slider(const Arg *arg) {
	getbrightness();
	if (!brightnessres)
		return;
	if (pctbrightness < 0 || pctbrightness > 100) {
		fprintf(stderr, "launch_brightness_slider: brightness %d is OOB\n", pctbrightness);
		free_brightness();
		return;
	}

	const int x = brightness_x;
	const int y = brightness_y;

	slider_callback.chkbox_fn = NULL;
	slider_callback.val_fn = &setbrightness;
	run_slider(x, y, pctbrightness, 0, 100, 0);
	free_brightness();
}

int setbrightness(long brightness) {
	if (!brightnessres)
		return 1;

	Atom backlight = XInternAtom(dpy, "Backlight", True);
	if (backlight != None) {
		for (int i = 0; i < brightnessres->noutput; ++i) {
			RROutput output = brightnessres->outputs[i];
			XRROutputInfo *oi = XRRGetOutputInfo(dpy, brightnessres, output);
			if (!oi)
				continue;
			if (oi->connection != RR_Connected) {
				XRRFreeOutputInfo(oi);
				continue;
			}

			Atom *props = NULL;
			int nprops = 0, has_backlight = 0;
			props = XRRListOutputProperties(dpy, output, &nprops);
			if (props) {
				for (int j = 0; j < nprops; ++j) {
					if (props[j] == backlight) {
						has_backlight = 1;
						break;
					}
				}
				XFree(props);
			}
			if (!has_backlight) {
				XRRFreeOutputInfo(oi);
				continue;
			}

			XRRPropertyInfo *pi = XRRQueryOutputProperty(dpy, output, backlight);
			if (!pi) {
				XRRFreeOutputInfo(oi);
				continue;
			}

			Atom actual_type;
			int actual_format;
			unsigned long nitems, bytes_after;
			unsigned char *data = NULL;

			if (XRRGetOutputProperty(dpy, output, backlight, 0, 4, False, False,
																AnyPropertyType, &actual_type, &actual_format,
																&nitems, &bytes_after, &data) != Success ||
					actual_format != 32 ||
					nitems < 1) {
				fprintf(stderr, "getbrightness: Couldn\'t read Backlight property\n");
				if (data)
					XFree(data);
				XFree(pi);
				XRRFreeOutputInfo(oi);
				continue;
			}

			long min = pi->range && pi->num_values >= 2 ? pi->values[0] : 0;
			long max = pi->range && pi->num_values >= 2 ? pi->values[1] : 100;

			pctbrightness = brightness;
			brightness = min + (max - min) * brightness / 100;
			XRRChangeOutputProperty(dpy, output, backlight,
															XA_INTEGER, 32, PropModeReplace,
															(unsigned char*)&brightness, 1);
			XFree(data);
			XFree(pi);
			XRRFreeOutputInfo(oi);
			XFlush(dpy);
			update_brightnessbar();
			return 0;
		}
	}
	for (int i=0;i<brightnessres->ncrtc;++i) {
		RRCrtc crtc = brightnessres->crtcs[i];
		XRRCrtcInfo *info = XRRGetCrtcInfo(dpy, brightnessres, crtc);
		if (!info)
			continue;
		if (info->mode != None) {
			const int size = XRRGetCrtcGammaSize(dpy, crtc);
			if (size <= 0) {
				XRRFreeCrtcInfo(info);
				continue;
			}

			XRRCrtcGamma *g = XRRAllocGamma(size);
			if (!g) {
				XRRFreeCrtcInfo(info);
				fprintf(stderr, "setbrightness: unable to alloc gamma ramp\n");
				continue;
			}
			pctbrightness = brightness;
			for (int i=0;i<size;++i) {
				const unsigned short p = (unsigned short)(65535.0 * i / (size - 1));
				g->red[i] = (unsigned short)(p * pctbrightness / 100.0);
				g->green[i] = (unsigned short)(p * pctbrightness / 100.0);
				g->blue[i] = (unsigned short)(p * pctbrightness / 100.0);
			}
			XRRSetCrtcGamma(dpy, crtc, g);
			XRRFreeGamma(g);
			XRRFreeCrtcInfo(info);
			update_brightnessbar();
			return 0;
		}
		XRRFreeCrtcInfo(info);
	}
	return 1;
}
#endif // BAR_BRIGHTNESSSLIDER_PATCH
