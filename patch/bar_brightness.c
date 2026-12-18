static int screenbrightness = -1;
#if BAR_BRIGHTNESSSLIDER_PATCH
static int brightness_x = 0;
static int brightness_y = 0;
#endif // BAR_BRIGHTNESSSLIDER_PATCH
#if BAR_BRIGHTNESSICON_PATCH
static Picture brightnessicon = None;
static int brightnessiconwidth = 0;
static int brightnessiconheight = 0;
#else
static char brightnesstext[5];
#endif // BAR_BRIGHTNESSICON_PATCH

#if BAR_BRIGHTNESSICON_PATCH
void setbrightnessicon() {
	if (brightnessicon != None)
		free_icon(brightnessicon);
	unsigned int picw, pich;
	brightnessicon = get_fileicon(brightnessiconfile, &picw, &pich);
	brightnessiconwidth = (int)picw;
	brightnessiconheight = (int)pich;
}
int width_brightnessbar(Bar *bar, BarArg *a) {
	return brightnessiconwidth;
}
#else
void update_brightnesstext() {
	getbrightness();
	snprintf(brightnesstext, sizeof(brightnesstext), "%d%%", screenbrightness);
}
int width_brightnessbar(Bar *bar, BarArg *a) {
	return TEXTWM(brightnesstext);
}
#endif // BAR_BRIGHTNESSICON_PATCH

int draw_brightnessbar(Bar *bar, BarArg *a) {
#if BAR_BRIGHTNESSSLIDER_PATCH
	brightness_x = a->x;
	brightness_y = a->y+a->h;
#endif // BAR_BRIGHTNESSSLIDER_PATCH

#if BAR_BRIGHTNESSICON_PATCH
	if (brightnessicon == None) {
		setbrightnessicon();
		if (brightnessicon == None)
			return 0;
	}
	draw_icon(drw, a->x, (a->h - brightnessiconheight) / 2, a->w, a->h, brightnessicon);
	return brightnessiconwidth + ICONSPACING;
#else
	update_brightnesstext();
	return drw_text(drw, a->x, a->y, a->w, a->h, lrpad / 2, brightnesstext, 0, True);
#endif // BAR_ALSAICON_PATCH
}

int click_brightnessbar(Bar *bar, Arg *arg, BarArg *a) {
	return ClkBrightness;
}

void getbrightness() {
	XRRScreenResources *res = XRRGetScreenResourcesCurrent(dpy, root);
	XRROutputInfo *oi = NULL;
	XRRPropertyInfo *pi = NULL;
	unsigned char *data = NULL;
	XRRCrtcInfo *info = NULL;
	XRRCrtcGamma *g = NULL;
	Atom backlight = XInternAtom(dpy, "Backlight", True);
	if (res && backlight != None) {
		for (int i = 0; i < res->noutput; ++i) {
			RROutput output = res->outputs[i];
			oi = XRRGetOutputInfo(dpy, res, output);
			if (!oi || oi->connection != RR_Connected) {
				if (oi) {
					XRRFreeOutputInfo(oi);
					oi = NULL;
				}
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
				oi = NULL;
				continue;
			}

			pi = XRRQueryOutputProperty(dpy, output, backlight);
			Atom actual_type;
			int actual_format;
			unsigned long nitems, bytes_after;

			if (!pi ||
					XRRGetOutputProperty(dpy, output, backlight, 0, 4, False, False,
																AnyPropertyType, &actual_type, &actual_format,
																&nitems, &bytes_after, &data) != Success ||
					actual_format != 32 ||
					nitems < 1) {
				fprintf(stderr, "getbrightness: Couldn\'t read Backlight property\n");
				goto done;
			}

			long min = pi->range && pi->num_values >= 2 ? pi->values[0] : 0;
			long max = pi->range && pi->num_values >= 2 ? pi->values[1] : 100;
			long current = *(long*)data;

			screenbrightness = (int)(100.0f * (current - min) / (max - min));
			goto done;
		}
	}
	if (res) for (int i=0;i<res->ncrtc;++i) {
		RRCrtc crtc = res->crtcs[i];
		info = XRRGetCrtcInfo(dpy, res, crtc);
		if (!info)
			continue;
		if (info->mode != None) {
			const int size = XRRGetCrtcGammaSize(dpy, crtc);
			if (size <= 0) {
				XRRFreeCrtcInfo(info);
				info = NULL;
				continue;
			}

			g = XRRGetCrtcGamma(dpy, crtc);
			if (g && g->size > 0) {
				screenbrightness = (int)(100.0f * g->red[g->size-1] / 65535.0 + 0.5);
				goto done;
			}
			else if (g) {
				XRRFreeGamma(g);
				g = NULL;
			}
		}
		XRRFreeCrtcInfo(info);
		info = NULL;
	}
done:
	if (info)
		XRRFreeCrtcInfo(info);
	if (g)
		XRRFreeGamma(g);
	if (data)
		XFree(data);
	if (pi)
		XFree(pi);
	if (oi)
		XRRFreeOutputInfo(oi);
	if (res)
		XRRFreeScreenResources(res);
}
int setbrightness(long brightness) {
	int ret = 0;
	XRRScreenResources *res = XRRGetScreenResourcesCurrent(dpy, root);
	XRROutputInfo *oi = NULL;
	XRRPropertyInfo *pi = NULL;
	unsigned char *data = NULL;
	XRRCrtcInfo *info = NULL;
	XRRCrtcGamma *g = NULL;
	Atom backlight = XInternAtom(dpy, "Backlight", True);
	if (res && backlight != None) {
		for (int i = 0; i < res->noutput; ++i) {
			RROutput output = res->outputs[i];
			oi = XRRGetOutputInfo(dpy, res, output);
			if (!oi || oi->connection != RR_Connected) {
				if (oi) {
					XRRFreeOutputInfo(oi);
					oi = NULL;
				}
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
				oi = NULL;
				continue;
			}

			pi = XRRQueryOutputProperty(dpy, output, backlight);
			Atom actual_type;
			int actual_format;
			unsigned long nitems, bytes_after;

			if (!pi ||
					XRRGetOutputProperty(dpy, output, backlight, 0, 4, False, False,
																AnyPropertyType, &actual_type, &actual_format,
																&nitems, &bytes_after, &data) != Success ||
					actual_format != 32 ||
					nitems < 1) {
				fprintf(stderr, "getbrightness: Couldn\'t read Backlight property\n");
				ret = 1;
				goto done;
			}

			long min = pi->range && pi->num_values >= 2 ? pi->values[0] : 0;
			long max = pi->range && pi->num_values >= 2 ? pi->values[1] : 100;

			screenbrightness = brightness;
			long value = min + (max - min) * brightness / 100;
			XRRChangeOutputProperty(dpy, output, backlight,
															XA_INTEGER, 32, PropModeReplace,
															(unsigned char*)&value, 1);
			XFlush(dpy);
			goto done;
		}
	}
	if (res) for (int i=0;i<res->ncrtc;++i) {
		RRCrtc crtc = res->crtcs[i];
		info = XRRGetCrtcInfo(dpy, res, crtc);
		if (!info)
			continue;
		if (info->mode != None) {
			const int size = XRRGetCrtcGammaSize(dpy, crtc);
			if (size <= 0) {
				XRRFreeCrtcInfo(info);
				info = NULL;
				continue;
			}

			g = XRRAllocGamma(size);
			if (!g) {
				fprintf(stderr, "setbrightness: unable to alloc gamma ramp\n");
				continue;
			}
			for (int i=0;i<size;++i) {
				screenbrightness = brightness;
				const unsigned short p = (unsigned short)(65535.0 * i / (size - 1));
				g->red[i] = (unsigned short)(p * screenbrightness / 100.0);
				g->green[i] = (unsigned short)(p * screenbrightness / 100.0);
				g->blue[i] = (unsigned short)(p * screenbrightness / 100.0);
			}
			XRRSetCrtcGamma(dpy, crtc, g);
			XRRFreeGamma(g);
			g = NULL;
		}
		XRRFreeCrtcInfo(info);
		info = NULL;
	}
	else {
		ret = 1;
	}
done:
	if (info)
		XRRFreeCrtcInfo(info);
	if (g)
		XRRFreeGamma(g);
	if (data)
		XFree(data);
	if (pi)
		XFree(pi);
	if (oi)
		XRRFreeOutputInfo(oi);
	if (res)
		XRRFreeScreenResources(res);
	return ret;
}

#if BAR_BRIGHTNESSSLIDER_PATCH
void launch_brightness_slider(const Arg *arg) {
	getbrightness();
	if (screenbrightness < 0 || screenbrightness > 100) {
		fprintf(stderr, "launch_brightness_slider: brightness %d is OOB\n", screenbrightness);
		return;
	}

	const int x = brightness_x;
	const int y = brightness_y;

	slider_callback.chkbox_fn = NULL;
	slider_callback.val_fn = &setbrightness;
	run_slider(x, y, screenbrightness, 0, 100, 0);
}
#endif // BAR_BRIGHTNESSSLIDER_PATCH
