int
width_launcher(Bar *bar, BarArg *a)
{
	int i, x = 0;

	for (i = 0; i < LENGTH(launchers); i++) {
#if BAR_STATUS2D_PATCH
		x += status2dtextlength(launchers[i].name) + lrpad;
#elif BAR_LAUNCHERICON_PATCH
		x += LAUNCHERICONSIZE + launchericonpad;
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
#if BAR_STATUS2D_PATCH
		w = status2dtextlength(launchers[i].name);
		drawstatusbar(a, launchers[i].name);
		a->x += w + lrpad;
#elif BAR_LAUNCHERICON_PATCH
		w = LAUNCHERICONSIZE;
		if (launchericons[i] == None) {
			unsigned int picw, pich;
			launchericons[i] =
				iconloader_loadfromfile(launchericonfiles[i], LAUNCHERICONSIZE, &picw, &pich);
		}
		if (launchericons[i] != None) {
			XRenderComposite(drw->dpy, PictOpOver, launchericons[i], None, drw->picture, 0, 0, 0, 0, x, a->y, w, w);
			x += w + launchericonpad;
		}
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
#if BAR_STATUS2D_PATCH
		x += status2dtextlength(launchers[i].name) + lrpad;
#elif BAR_LAUNCHERICON_PATCH
		x += LAUNCHERICONSIZE + launchericonpad;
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
