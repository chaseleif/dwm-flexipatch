long slider_value(int y, int top, int height, long min, long max) {
	if (y < top) y = top;
	if (y > top+height) y = top+height;
	return max - ((long)(y-top)*(max-min)+height/2)/height;
}

void run_slider(int x, int y, slider_settings *slider) {
	const long range = slider->max - slider->min;
	const long step = range / 10;
	const long tick = range / 100;

	/* dimensions and origins from the top */
	unsigned int mutetext_w, mutetext_h, pcttext_w, pcttext_h;
	drw_font_getexts(drw->fonts, "mute", 4, &mutetext_w, &mutetext_h);
	drw_font_getexts(drw->fonts, "100%", 4, &pcttext_w, &pcttext_h);
	const int width = (alsabar_width>=mutetext_w)?
										alsabar_width : mutetext_w;
	const int bar_w = (alsabar_slider_width<=width)?
										alsabar_slider_width : width;
	const int bar_h = alsabar_slider_height;
	const int bar_x = (width - bar_w)/2;
	const int bar_y = alsabar_vpad;
	const int pcttext_x = (width - pcttext_w)/2;
	const int pcttext_y = bar_y + bar_h + ICONSPACING;
	const int chkbox_w = alsabar_muteboxsz;
	const int chkbox_x = (width - chkbox_w)/2;
	const int chkbox_y = pcttext_y + mutetext_h + ICONSPACING;
	const int mutetext_x = (width - mutetext_w)/2;
	const int mutetext_y = chkbox_y + chkbox_w + alsabar_vpad;
	const int height = (slider->chkbox_fn)?
										mutetext_y + mutetext_h + alsabar_vpad : pcttext_y + pcttext_h;

	/* prepare the window */
	int borderwidth = 0;
	XSetWindowAttributes wa = {
		.override_redirect = True,
		#if BAR_ALPHA_PATCH
		.background_pixel = 0,
		.border_pixel = 0,
		.colormap = cmap,
		#else
		.background_pixmap = ParentRelative,
		#endif // BAR_ALPHA_PATCH
		.event_mask = ButtonPressMask|ExposureMask|ButtonReleaseMask|KeyPressMask
	};
	#if BAR_ALPHA_PATCH
	Window window = XCreateWindow(dpy, root,
																x, y, width, height, borderwidth,
																depth, InputOutput, visual,
																CWOverrideRedirect|CWBackPixel|CWBorderPixel|CWColormap|CWEventMask,
																&wa);
	#else
	Window window = XCreateWindow(dpy, root,
																x, y, width, height, borderwidth,
																DefaultDepth(dpy, screen), CopyFromParent,
																DefaultVisual(dpy, screen),
																CWOverrideRedirect|CWBackPixmap|CWEventMask,
																&wa);
	#endif // BAR_ALPHA_PATCH

	/* show the window */
	XMapWindow(dpy, window);
	XSelectInput(dpy, window,
								ExposureMask | ButtonPressMask |
								ButtonReleaseMask | PointerMotionMask | KeyPressMask);
	XGrabPointer(dpy, window,
								True,
								ButtonPressMask | PointerMotionMask | ButtonReleaseMask,
								GrabModeAsync, GrabModeAsync,
								None, None, CurrentTime);
	XGrabKeyboard(dpy, window, True, GrabModeAsync, GrabModeAsync, CurrentTime);
	XMapRaised(dpy, window);

	/* event loop */
	int dragging = 0;
	long preclick_val = *slider->val;
	do {
		XEvent event;
		XNextEvent(dpy, &event);
		const long currentval = *slider->val;
		/* draw the screen */
		if (event.type == Expose) {
			XClearWindow(dpy, window);
			drw_setscheme(drw, scheme[SchemeNorm]);
			drw_rect(drw, 0, 0, width, height, 1, 1);
			drw_setscheme(drw, scheme[SchemeHidNorm]);
			drw_rect(drw, bar_x, bar_y, bar_w, bar_h, 1, 0);
			drw_setscheme(drw, scheme[SchemeNorm]);

			const int pct = (int)((currentval - slider->min) * 100 / range);
			const int pctfilled = bar_h * pct / 100;
			const int fill_y = bar_y + bar_h - pctfilled;
			drw_rect(drw, bar_x, fill_y, bar_w, pctfilled, 1, 0);

			char pcttext[5];
			snprintf(pcttext, sizeof(pcttext), "%d%%", pct);
			drw_text(drw, pcttext_x, pcttext_y,
							pcttext_w, pcttext_h, 0, pcttext, 0, 0);
			if (slider->chkbox_fn) {
				drw_rect(drw, chkbox_x, chkbox_y, chkbox_w, chkbox_w, !(*slider->chkbox), 0);
				drw_text(drw, mutetext_x, mutetext_y,
								mutetext_w, mutetext_h, 0, "mute", 0, 0);
			}
			drw_map(drw, window, 0, 0, width, height);
		}
		/* keyboard */
		else if (event.type == KeyPress) {
			int handled = 1;
			switch(XLookupKeysym(&event.xkey, 0)) {
				case XK_Home:
					*slider->val = slider->max;
					break;
				case XK_Page_Up:
					*slider->val += step;
					break;
				case XK_Up:
					*slider->val += tick;
					break;
				case XK_Down:
					*slider->val -= tick;
					break;
				case XK_Page_Down:
					*slider->val -= step;
					break;
				case XK_End:
					*slider->val = slider->min;
					break;
				default:
					handled = 0;
					break;
			}
			/* destroy slider on extraneous keypresses */
			if (!handled)
				break;
		}
		/* mouse */
		else if (event.type == ButtonPress) {
			/* mwheel down */
			if (event.xbutton.button == Button4)
				*slider->val += tick;
			/* mwheel up */
			else if (event.xbutton.button == Button5)
				*slider->val -= tick;
			/* destroy slider on click not within slider */
			else if (event.xbutton.x < 0 || event.xbutton.y < 0 ||
								event.xbutton.x > width || event.xbutton.y > height)
				break;
			/* no-op, not a left click */
			else if (event.xbutton.button != Button1)
				;
			/* within the checkbox button */
			else if (slider->chkbox_fn &&
					event.xbutton.x >= chkbox_x &&
					event.xbutton.x <= chkbox_x + chkbox_w &&
					event.xbutton.y >= chkbox_y &&
					event.xbutton.y <= chkbox_y + chkbox_w) {
				if (slider->chkbox_fn())
					break;
				XClearArea(dpy, window, 0, 0, 0, 0, True);
			}
			/* within the slider bar */
			else if (event.xbutton.x >= bar_x &&
								event.xbutton.x <= bar_x + bar_w &&
								event.xbutton.y >= bar_y &&
								event.xbutton.y <= bar_y+bar_h) {
				dragging = 1;
				preclick_val = *slider->val;
				*slider->val = slider_value(event.xbutton.y, bar_y, bar_h, slider->min, slider->max);
			}
		}
		/* drag slider */
		else if (event.type == MotionNotify && dragging) {
			/* went outside of the slider, release drag */
			if (event.xbutton.x < 0 || event.xbutton.y < 0 ||
					event.xbutton.x > width || event.xbutton.y > height) {
				dragging = 0;
				/* restore value to previous value */
				*slider->val = preclick_val;
			}
			else {
				*slider->val = slider_value(event.xmotion.y, bar_y, bar_h, slider->min, slider->max);
			}
		}
		/* ensure we're not dragging */
		else if (event.type == ButtonRelease) {
			dragging = 0;
		}
		/* clamp value into range and adjust as-needed */
		if (*slider->val > slider->max)
			*slider->val = slider->max;
		if (*slider->val < slider->min)
			*slider->val = slider->min;
		if (*slider->val != currentval) {
			if (slider->val_fn(currentval))
				break;
			XClearArea(dpy, window, 0, 0, 0, 0, True);
		}
	}while(1);

	XUngrabKeyboard(dpy, CurrentTime);
	XUngrabPointer(dpy, CurrentTime);
	XDestroyWindow(dpy, window);
}
