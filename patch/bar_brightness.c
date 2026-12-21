static long pctbrightness = -1;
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

void
free_brightness()
{
	if (brightnessres)
		XRRFreeScreenResources(brightnessres);
	brightnessres = NULL;
}

void
cleanup_brightness()
{
	free_brightness();
	#if BAR_BRIGHTNESSICON_PATCH
	if (brightnessicon != None)
		free_icon(brightnessicon);
	brightnessicon = None;
	#endif // BAR_BRIGHTNESSICON_PATCH
}

int
set_brightnessbar()
{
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

void
update_brightnessbar()
{
	if (!set_brightnessbar())
		drawbars();
}

int
width_brightnessbar(Bar *bar, BarArg *a)
{
	#if BAR_BRIGHTNESSICON_PATCH
	return brightnessiconwidth + ICONSPACING;
	#else
	return TEXTWM(brightnesstext);
	#endif // BAR_BRIGHTNESSICON_PATCH
}

int
draw_brightnessbar(Bar *bar, BarArg *a)
{
	#if BAR_BRIGHTNESSSLIDER_PATCH
	brightness_x = a->x + a->w / 2;
	brightness_y = (topbar)? a->y + a->h : bar->by;
	#endif // BAR_BRIGHTNESSSLIDER_PATCH

	#if BAR_BRIGHTNESSICON_PATCH
	if (brightnessicon == None) {
		getsetbrightness(-1);
		free_brightness();
		set_brightnessbar();
	}
	else if (brightnessiconfile == brightnessiconerror && pctbrightness > -10) {
		--pctbrightness;
		getsetbrightness(-1);
		free_brightness();
		if (pctbrightness >= 0)
			set_brightnessbar();
	}
	draw_icon(drw, a->x, (a->h - brightnessiconheight) / 2, a->w, a->h, brightnessicon);
	return brightnessiconwidth + ICONSPACING;
	#else
	if (brightnesstext_int < 0 && pctbrightness > -10) {
		--pctbrightness;
		getsetbrightness(-1);
		free_brightness();
		if (pctbrightness >= 0)
			set_brightnessbar();
	}
	return drw_text(drw, a->x, a->y, a->w, a->h, lrpad / 2, brightnesstext, 0, True);
	#endif // BAR_BRIGHTNESSICON_PATCH
}

int
click_brightnessbar(Bar *bar, Arg *arg, BarArg *a)
{
	#if BAR_BRIGHTNESSICON_PATCH
	if (brightnessiconfile == brightnessiconerror) {
	#else
	if (brightnesstext_int < 0) {
	#endif // BAR_BRIGHTNESSICON_PATCH
		getsetbrightness(-1);
		free_brightness();
		if (pctbrightness >= 0)
			update_brightnessbar();
	}
	return ClkBrightness;
}

#if BAR_BRIGHTNESSSLIDER_PATCH
void
launch_brightness_slider(const Arg *arg)
{
	getsetbrightness(-1);
	if (!brightnessres)
		return;
	if (pctbrightness < 0 || pctbrightness > 100) {
		fprintf(stderr, "launch_brightness_slider: brightness %ld is OOB\n", pctbrightness);
		free_brightness();
		return;
	}

	slider_settings slider = {
		.min = 0,
		.max = 100,
		.val = &pctbrightness,
		.chkbox = NULL,
		.val_fn = &brightness_changed,
		.chkbox_fn = NULL,
		.chkbox_text = NULL
	};
	run_slider(brightness_x, brightness_y, &slider);
	free_brightness();
}

int
brightness_changed(long previousbrightness)
{
	(void)previousbrightness;
	return (getsetbrightness(pctbrightness));
}
#endif // BAR_BRIGHTNESSSLIDER_PATCH

/* if brightness < 0 then it is get, otherwise it is set (0-100) */
int
getsetbrightness(long brightness)
{
	if (brightness < 0) {
		brightnessres = XRRGetScreenResourcesCurrent(dpy, root);
		if (!brightnessres)
			return 1;
	}
	else if (!brightnessres)
		return 1;
	else if (brightness > 100) {
		free_brightness();
		return 1;
	}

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
			                         actual_format != 32 || nitems < 1) {
				fprintf(stderr, "getbrightness: Couldn\'t read Backlight property\n");
				if (data)
					XFree(data);
				XFree(pi);
				XRRFreeOutputInfo(oi);
				continue;
			}

			long min = pi->range && pi->num_values >= 2 ? pi->values[0] : 0;
			long max = pi->range && pi->num_values >= 2 ? pi->values[1] : 100;
			if (brightness < 0) {
				minbrightness = min;
				maxbrightness = max;
				pctbrightness = *(long*)data;
				pctbrightness = (long)(0.5f + 100.0f * ((float)pctbrightness - minbrightness) / (maxbrightness - minbrightness));
			}
			else {
				pctbrightness = (int)brightness;
				brightness = min + (max - min) * brightness / 100;
				XRRChangeOutputProperty(dpy, output, backlight,
				                        XA_INTEGER, 32, PropModeReplace,
				                        (unsigned char*)&brightness, 1);
				update_brightnessbar();
				XFlush(dpy);
			}

			XFree(data);
			XFree(pi);
			XRRFreeOutputInfo(oi);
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

			XRRCrtcGamma *g;
			if (brightness < 0) {
				g = XRRGetCrtcGamma(dpy, crtc);
				if (g) {
					if (g->size > 0) {
						minbrightness = 0;
						maxbrightness = 100;
						pctbrightness = (long)(0.5f + 100.0f * g->red[g->size-1] / 65535.0f);
						XRRFreeGamma(g);
						XRRFreeCrtcInfo(info);
						return 0;
					}
					XRRFreeGamma(g);
				}
			}
			else if (!(g = XRRAllocGamma(size))) {
				fprintf(stderr, "setbrightness: unable to alloc gamma ramp\n");
			}
			else {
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
		}
		XRRFreeCrtcInfo(info);
	}
	fprintf(stderr, "brightness: unable to %s\n", (brightness<0)? "get" : "set");
	return 1;
}
