void exitdwm(const Arg *arg) {
	FILE *exit_menu = popen (
		"echo -e \""
			"   lock\n"
			"  logout\n"
			"  reboot\n"
			" shutdown\n"
#if SELFRESTART_PATCH
			"restart dwm"
#endif
			"\" | "
			"dmenu "
			"-l 5 "
			"-fn \"monospace:size=20\" "
			"-nb \"#222222\" "
			"-nf \"#444444\" "
			"-sb \"#00BA00\" "
			"-sf \"#EEEEEE\" "
			"-p \"   exit\" "
			"-c "
			"-noi "
			"-pf \"#00BA00\" "
			"-pb \"#222222\" "
			"-z 100"
		,
		"r"
	);
	/*
	dmenu is patched to allow non-standard options:
		-c		centers menu on screen
		-noi	menu doesn't expect input (no cursor)
		-pf		foreground color of prompt
		-pb		background color of prompt
		-z		set width of menu
	*/

	char exit_action[16];

	if (!exit_menu || fscanf(exit_menu, "%15[a-z ]", exit_action) == EOF) {
		fputs("Error. Failure in exitdwm.", stderr);
		pclose(exit_menu);
		return;
	}
	pclose(exit_menu);
	const char *action = exit_action;
	while (*action && *action==' ') { ++action; }

	if (!strcmp(action, "lock")) spawn(&(Arg){ .v = lockcmd });
	else if (!strcmp(action, "logout")) quit(NULL);
	else if (!strcmp(action, "reboot")) spawn(&(Arg){ .v = rebootcmd });
	else if (!strcmp(action, "shutdown")) spawn(&(Arg){ .v = shutdowncmd });
#if SELFRESTART_PATCH
	else if (!strcmp(action, "restart dwm")) self_restart(NULL);
#endif
}
