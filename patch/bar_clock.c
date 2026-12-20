static char clocktext[32];
pthread_t clockthread;
pthread_mutexattr_t clocklock_attr;
#if CLOCK_CALENDAR_PATCH
static int clock_x = 0;
static int clock_y = 0;
static Window calendar_w = None;

void calendar_click(const Arg *arg) {
	if (calendar_w != None)
		kill_calendar();
	else
		spawn(&(Arg){ .v = calendarcmd });
}

void kill_calendar() {
	if (calendar_w == None)
		return;

	XEvent event = { 0 };
	event.xclient.type = ClientMessage;
	event.xclient.window = calendar_w;
	event.xclient.message_type = XInternAtom(dpy, "WM_PROTOCOLS", True);
	event.xclient.format = 32;
	event.xclient.data.l[0] = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
	event.xclient.data.l[1] = CurrentTime;
	XSendEvent(dpy, calendar_w, False, NoEventMask, &event);
	calendar_w = None;
}
#endif // CLOCK_CALENDAR_PATCH

int width_clock(Bar *bar, BarArg *a) {
	return TEXTWM(clocktext);
}

int draw_clock(Bar *bar, BarArg *a) {
#if CLOCK_CALENDAR_PATCH
	clock_x = a->x;
	#if BAR_BORDER_PATCH
	clock_y = (topbar)? a->y + a->h : bar->by - calendar_h - borderpx - barborderpx;
	#else
	clock_y = (topbar)? a->y + a->h : bar->by - calendar_h - borderpx * 2;
	#endif // BAR_BORDER_PATCH
#endif // CLOCK_CALENDAR_PATCH
	int x = 0;
	if (atomic_load(&runclock)) {
		pthread_mutex_lock(&clocklock);
		x = drw_text(drw, a->x, a->y, a->w, a->h, lrpad/2, clocktext, 0, True);
		pthread_mutex_unlock(&clocklock);
	}
	return x;
}

int click_clock(Bar *bar, Arg *arg, BarArg *a) {
	return ClkClockText;
}

void init_clock(void) {
	atomic_store(&runclock, false);
	if (!pthread_mutexattr_init(&clocklock_attr)) {
		if (!pthread_mutexattr_setrobust(&clocklock_attr, PTHREAD_MUTEX_ROBUST)) {
			atomic_store(&runclock, true);
			pthread_mutex_init(&clocklock, &clocklock_attr);
		}
		pthread_mutexattr_destroy(&clocklock_attr);
	}
	if (!atomic_load(&runclock)) {
		atomic_store(&runclock, true);
		pthread_mutex_init(&clocklock, NULL);
	}
	pthread_cond_init(&wakeclock, NULL);

	if (pthread_create(&clockthread, NULL, updateclock, NULL))
		atomic_store(&runclock, false);
}

void stop_clock(void) {
	/* runclock indicates whether the thread is running */
	if (atomic_load(&runclock)) {
		/* tell the thread to quit then finish other cleanup */
		atomic_store(&runclock, false);
		pthread_cond_signal(&wakeclock);
	}
	else atomic_store(&runclock, true);
	/* runclock now indicates whether there was a failure in thread creation */
}

void cleanup_clock(void) {
	/* complete cleanup, join the thread and destroy pthread inits */
	if (!atomic_load(&runclock))
		pthread_join(clockthread, NULL);
	pthread_cond_destroy(&wakeclock);
	pthread_mutex_destroy(&clocklock);
}

void *updateclock(void *arg) {
	(void)arg;
	/* we lock the clocktext */
	pthread_mutex_lock(&clocklock);
	/* timestr gets our current time string during update checks */
	char *timestr = malloc(sizeof(clocktext));
	*timestr = '\0';
	/* clocktext is what is printed on the bar, we need to use strcmp below */
	strcpy(clocktext, "dwm");

	while (atomic_load(&runclock)) {
		time_t now = time(NULL);
		struct tm tm;
		if (now != (time_t)-1 && localtime_r(&now, &tm) != NULL) {
			/* the current time goes into timestr */
			strftime(timestr, 32, strftime_format, &tm);
			/* if it is not the same as clocktext then update clocktext */
			if (strcmp(timestr, clocktext)) {
				strcpy(clocktext, timestr);
				pthread_mutex_unlock(&clocklock);
				drawbars();
				pthread_mutex_lock(&clocklock);
			}
		}

		struct timespec deadline;
		clock_gettime(CLOCK_REALTIME, &deadline);
		deadline.tv_sec += clockthreadfrequency;
		while (atomic_load(&runclock)) {
			const int ret = pthread_cond_timedwait(&wakeclock, &clocklock, &deadline);
			/* clockthreadfrequency seconds have elapsed */
			if (ret == ETIMEDOUT)
				break;
			/* the mutex is robust, so this could potentially happen */
			if (ret == EOWNERDEAD) {
				/* kill the clock */
				atomic_store(&runclock, false);
				break;
			}
			/* any other reason for waking, including signal, recheck condition */
		}
	}
	pthread_mutex_unlock(&clocklock);
	free(timestr);

	return NULL;
}
