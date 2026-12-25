#if BAR_LAUNCHERICON_PATCH
static Picture launchericons[LENGTH(launchers)];

void
freelaunchericons()
{
	int i;
	for (i=0; i < LENGTH(launchers); ++i) {
		if (launchericons[i] != None)
			free_icon(launchericons[i]);

		launchericons[i] = None;
	}
}
#endif // BAR_LAUNCHERICON_PATCH

int
width_launcher(Bar *bar, BarArg *a)
{
	int i, x = 0;

	for (i = 0; i < LENGTH(launchers); i++) {
#if BAR_LAUNCHERICON_PATCH
		x += ICONSIZE + ICONSPACING;
#elif BAR_STATUS2D_PATCH
		x += status2dtextlength(launchers[i].name) + lrpad;
#else
		x += TEXTW(launchers[i].name);
#endif // BAR_STATUS2D_PATCH | BAR_LAUNCHERICON_PATCH
	}
	return x + 4; /* hardcode- add extra padding */
}

int
draw_launcher(Bar *bar, BarArg *a)
{
	int i, x = a->x, w = 0;

	for (i = 0; i < LENGTH(launchers); i++) {
#if BAR_LAUNCHERICON_PATCH
		w = ICONSIZE;
		if (launchericons[i] == None) {
			unsigned int picw, pich;
			launchericons[i] = get_fileicon(launchericonfiles[i], &picw, &pich);
		}
		if (launchericons[i] != None) {
			draw_icon(drw, x, (a->h - ICONSIZE) / 2, w, w, launchericons[i]);
			x += w + ICONSPACING;
		}
#elif BAR_STATUS2D_PATCH
		w = status2dtextlength(launchers[i].name);
		drawstatusbar(a, launchers[i].name);
		a->x += w + lrpad;
#else
		w = TEXTW(launchers[i].name);
		drw_text(drw, x, a->y, w, bh, lrpad / 2, launchers[i].name, 0, True);
		x += w;
#endif // BAR_STATUS2D_PATCH | BAR_LAUNCHERICON_PATCH
	}
#if BAR_STATUS2D_PATCH
	return a->x;
#else
	return x;
#endif // BAR_STATUS2D_PATCH
}

int
click_launcher(Bar *bar, Arg *arg, BarArg *a)
{
	int i, x = 0;

	for (i = 0; i < LENGTH(launchers); i++) {
#if BAR_LAUNCHERICON_PATCH
		x += ICONSIZE + ICONSPACING;
#elif BAR_STATUS2D_PATCH
		x += status2dtextlength(launchers[i].name) + lrpad;
#else
		x += TEXTW(launchers[i].name);
#endif // BAR_STATUS2D_PATCH | BAR_LAUNCHERICON_PATCH
		if (a->x < x) {
		    spawn(&launchers[i].command);
		    break;
		}
	}
	return -1;
}
