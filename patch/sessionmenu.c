#if BAR_SESSION_PATCH || BAR_SESSIONICON_PATCH
static int sessionbar_x = 0;
static int sessionbar_y = 0;
#endif // BAR_SESSION_PATCH | BAR_SESSIONICON_PATCH
#if BAR_SESSIONICON_PATCH
static Picture sessionicon = None;
static int sessioniconwidth = 0;
static int sessioniconheight = 0;
#endif // BAR_SESSIONICON_PATCH

#if BAR_SESSIONICON_PATCH
void
freesessionicon()
{
	if (sessionicon != None)
		free_icon(sessionicon);

	sessionicon = None;
}

void
setsessionicon()
{
	if (sessionicon != None)
		free_icon(sessionicon);
	unsigned int picw, pich;
	sessionicon = get_fileicon(sessioniconfile, &picw, &pich);
	sessioniconwidth = (int)picw;
	sessioniconheight = (int)pich;
}

int
width_sessionbar(Bar *bar, BarArg *a)
{
	return sessioniconwidth + ICONSPACING;
}
#elif BAR_SESSION_PATCH
int
width_sessionbar(Bar *bar, BarArg *a)
{
	return TEXTWM(sessiontext);
}
#endif // BAR_SESSIONICON_PATCH | BAR_SESSION_PATCH

#if BAR_SESSION_PATCH || BAR_SESSIONICON_PATCH
int
draw_sessionbar(Bar *bar, BarArg *a)
{
	sessionbar_x = a->x + a->w / 2;
	sessionbar_y = (topbar)? a->y + a->h : bar->by;

	#if BAR_SESSIONICON_PATCH
	if (sessionicon == None) {
		setsessionicon();
	}
	draw_icon(drw, a->x, (a->h - sessioniconheight) / 2, a->w, a->h, sessionicon);
	return sessioniconwidth + ICONSPACING;
	#else
	return drw_text(drw, a->x, a->y, a->w, a->h, lrpad / 2, sessiontext, 0, True);
	#endif // BAR_SESSIONICON_PATCH
}

int
click_sessionbar(Bar *bar, Arg *arg, BarArg *a)
{
	arg->i = 42;
	return ClkSession;
}
#endif // BAR_SESSION_PATCH | BAR_SESSIONICON_PATCH

void exitdwm(const Arg *arg) {
	const char *choices[] = {"lock", "logout", "reboot", "shutdown",
	#if SELFRESTART_PATCH
	"restart dwm",
	#endif // SELFRESTART_PATCH
	NULL };

	#if BAR_SESSION_PATCH || BAR_SESSIONICON_PATCH
	int x = ((int)arg->i)? (selmon->mx + selmon->mw) / 2 : sessionbar_x;
	int y = ((int)arg->i)? (selmon->my + selmon->mh) / 2 : sessionbar_y;
	#else
	int x = (selmon->mx + selmon->mw) / 2;
	int y = (selmon->my + selmon->mh) / 2;
	#endif // BAR_SESSION_PATCH | BAR_SESSIONICON_PATCH
	const char *choice = run_dialog(x, y, "dwm", choices);

	if (!choice)
		return;

	if (!strcmp(choice, "lock")) spawn(&(Arg){ .v = lockcmd });
	else if (!strcmp(choice, "logout")) quit(NULL);
	else if (!strcmp(choice, "reboot")) spawn(&(Arg){ .v = rebootcmd });
	else if (!strcmp(choice, "shutdown")) spawn(&(Arg){ .v = shutdowncmd });
	#if SELFRESTART_PATCH
	else if (!strcmp(choice, "restart dwm")) self_restart(NULL);
	#endif // SELFRESTART_PATCH
}
