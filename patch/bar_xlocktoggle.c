static int xlocktogglestate = -1;
#if BAR_XLOCKTOGGLEICON_PATCH
static Picture xlocktoggleicon = None;
static int xlocktoggleiconwidth = 0;
static int xlocktoggleiconheight = 0;
#else
static char xlocktoggletext[9];
#endif // BAR_XLOCKTOGGLEICON_PATCH

void
getxtogglestate()
{
	char path[PATH_MAX];
	char *home = getenv("HOME");
	if (!home)
		return;
	snprintf(path, sizeof(path), "%s/.xscreensaver", home);
	FILE *infile = fopen(path, "r");
	if (!infile)
		return;

	char *line = NULL;
	size_t len = 0;
	while (getline(&line, &len, infile) != -1) {
		if (strncmp(line, "lock:", 5))
			continue;
		char *s = line + 6;
		while (*s == ' ' || *s == '\t') {
			++s;
		}
		if (strncmp(s, "True", 4))
			xlocktogglestate = 0;
		else
			xlocktogglestate = 1;
		break;
	}
	free(line);
	fclose(infile);
}

#if BAR_XLOCKTOGGLEICON_PATCH
void freexlocktoggleicon()
{
	if (xlocktoggleicon != None)
		free_icon(xlocktoggleicon);

	xlocktoggleicon = None;
}

void
setxlocktoggleicon()
{
	if (xlocktoggleicon != None)
		free_icon(xlocktoggleicon);
	unsigned int picw, pich;
	if (!xlocktogglestate)
		xlocktoggleicon = get_fileicon(lockdisabled_icon, &picw, &pich);
	else
		xlocktoggleicon = get_fileicon(lockenabled_icon, &picw, &pich);
	xlocktoggleiconwidth = (int)picw;
	xlocktoggleiconheight = (int)pich;
}

int
width_xlocktogglebar(Bar *bar, BarArg *a)
{
	return xlocktoggleiconwidth + ICONSPACING;
}
#else
void
update_xlocktoggletext()
{
	getxlocktoggle();
	snprintf(xlocktoggletext, sizeof(xlocktoggletext), "%s",
	          (xtogglestate)? "enabled" : "disabled");
}
int
width_xlocktogglebar(Bar *bar, BarArg *a)
{
	return TEXTWM(xlocktoggletext);
}
#endif // BAR_XLOCKTOGGLEICON_PATCH

int
draw_xlocktogglebar(Bar *bar, BarArg *a)
{
	#if BAR_XLOCKTOGGLEICON_PATCH
	if (xlocktoggleicon == None) {
		setxlocktoggleicon();
		if (xlocktoggleicon == None)
			return 0;
	}
	draw_icon(drw, a->x, (a->h - xlocktoggleiconheight) / 2, a->w, a->h, xlocktoggleicon);
	return xlocktoggleiconwidth + ICONSPACING;
	#else
	update_xlocktoggletext();
	return drw_text(drw, a->x, a->y, a->w, a->h, lrpad / 2, xlocktoggletext, 0, True);
	#endif // BAR_ALSAICON_PATCH
}

int
click_xlocktogglebar(Bar *bar, Arg *arg, BarArg *a)
{
	return ClkXLockToggle;
}

void
toggle_xlock(const Arg *arg)
{
	const char *home = getenv("HOME");
	if (!home)
		return;
	
	char path[PATH_MAX];
	char temp_path[PATH_MAX];

	if (snprintf(path, sizeof(path), "%s/.xscreensaver", home) >= sizeof(path) ||
	    snprintf(temp_path, sizeof(temp_path), "%s.tmp.XXXXXX", path) >= sizeof(temp_path))
		return;

	FILE *infile = fopen(path, "r");
	if (!infile)
		return;

	int fd = mkstemp(temp_path);
	if (fd == -1) {
		fclose(infile);
		return;
	}

	FILE *outfile = fdopen(fd, "w");
	if (!outfile) {
		fclose(infile);
		close(fd);
		unlink(temp_path);
		return;
	}

	char *line = NULL;
	size_t len = 0;
	while (getline(&line, &len, infile) != -1) {
		if (!strncmp(line, "lock:", 5)) {
			fprintf(outfile, "lock:\t\t%s\n", (xlocktogglestate)? "False" : "True");
		}
		else if (!strncmp(line, "mode:", 5)) {
			fprintf(outfile, "mode:\t\t%s\n", (xlocktogglestate)? "off" : "random");
		}
		else {
			fputs(line, outfile);
		}
	}
	free(line);
	fclose(infile);
	fclose(outfile);
	rename(temp_path, path);
	xlocktogglestate = !xlocktogglestate;
	#if BAR_XLOCKTOGGLEICON_PATCH
	setxlocktoggleicon();
	drawbars();
	#else
	update_xlocktoggletext();
	#endif // BAR_XLOCKTOGGLEICON_PATCH
}
