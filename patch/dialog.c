int
dialog_choice(int x, int y, int width, int height, int pad, int title_h, int item_h)
{
	int choice;
	if (x < pad ||
	    x > width-pad ||
	    y < ((title_h > 0)? title_h + pad * 2 : pad) ||
	    y > height - pad)
		return -1;
	if (title_h > 0)
		y -= title_h + pad * 2;
	else
		y -= pad;
	for (choice=0; y >= 0;++choice, y-=item_h+pad) {
		if (y < item_h)
			break;
	}
	return choice;
}
const char *
run_dialog(int x, int y, const char *title, const char *choices[])
{
	const int pad = 5;
	const int borderwidth = 0;

	unsigned int title_x, title_w, title_h, item_w, item_h, width, height;
	unsigned int *text_w, *text_h, *text_x, *text_y;
	int pos_y, i, nchoices;

	for (nchoices=0;choices[nchoices];++nchoices) {
		;
	}
	if (!nchoices)
		return NULL;

	text_w = malloc(sizeof(unsigned int) * nchoices);
	text_h = malloc(sizeof(unsigned int) * nchoices);
	text_x = malloc(sizeof(unsigned int) * nchoices);
	text_y = malloc(sizeof(unsigned int) * nchoices);

	if (title) {
		drw_font_getexts(drw->fonts, title, strlen(title), &title_w, &title_h);
	}
	width = (title)? title_w : 0;
	item_h = (title)? title_h : 0;

	for (int i=0;i<nchoices;++i) {
		drw_font_getexts(drw->fonts, choices[i], strlen(choices[i]), &text_w[i], &text_h[i]);
		if (text_w[i] > width)
			width = text_w[i];
		if (text_h[i] > item_h)
			item_h = text_h[i];
	}

	height = ((title)? pad + title_h : 0) + pad + (item_h + pad) * nchoices;
  item_w = width;
	width += pad * 2;
	title_x = (width - title_w) / 2;

	pos_y = pad + ((title)? title_h + pad : 0);
	for (int i=0;i<nchoices;++i) {
		text_x[i] = (width - text_w[i]) / 2;
		text_y[i] = pos_y + (item_h - text_h[i]) / 2;
		pos_y += item_h + pad;
	}

	x -= width / 2;
	if (x < 0)
		x = 0;
	
	if (x + width > selmon->mx + selmon->mw)
		x = selmon->mx + selmon->mw - width;

	if (y == (selmon->my + selmon->mh) / 2)
		y -= height / 2;
	else {
		#if BAR_BORDER_PATCH
		y = (topbar)?
			y + borderpx + barborderpx :
			height + borderpx + barborderpx;
		#else
		y = (topbar)?
			y + borderpx * 2 :
			y - height + borderpx * 2;
		#endif // BAR_BORDER_PATCH
	}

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

	XMapWindow(dpy, window);
	XSelectInput(dpy, window, ExposureMask | ButtonPressMask |
	              ButtonReleaseMask | PointerMotionMask | KeyPressMask);
	XGrabPointer(dpy, window, True,
	              ButtonPressMask | PointerMotionMask | ButtonReleaseMask,
	              GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
	XGrabKeyboard(dpy, window, True, GrabModeAsync, GrabModeAsync, CurrentTime);
	XMapRaised(dpy, window);

	int choice = 0;
	int click_val = 0;
	int dragging = 0;
	int select_val = 0;
	int ret = nchoices;
	do {
		XEvent event;
		XNextEvent(dpy, &event);
		if (event.type == Expose) {
			XClearWindow(dpy, window);
			drw_setscheme(drw, scheme[SchemeNorm]);
			drw_rect(drw, 0, 0, width, height, 1, 1);

			if (title) {
				drw_setscheme(drw, scheme[SchemeTitleNorm]);
				drw_text(drw, title_x, pad, title_w, title_h, 0, title, 0, 0);
				pos_y = title_h + pad * 2;
			} else {
				pos_y = pad;
			}

			for (i=0;i<nchoices;++i) {
				if (i == choice) {
					drw_setscheme(drw, scheme[SchemeSel]);
					drw_rect(drw, pad, pos_y, item_w, item_h, 1, 1);
					drw_text(drw, text_x[i], text_y[i], text_w[i], text_h[i], 0, choices[i], 0, 0);
				} else {
					drw_setscheme(drw, scheme[SchemeNorm]);
					drw_rect(drw, pad, pos_y, item_w, item_h, 1, 1);
					drw_text(drw, text_x[i], text_y[i], text_w[i], text_h[i], 0, choices[i], 0, 0);
				}
				pos_y += item_h + pad;
			}
			drw_map(drw, window, 0, 0, width, height);
		}
		else if (event.type == KeyPress) {
			int handled = 1;
			switch(XLookupKeysym(&event.xkey, 0)) {
			case XK_Home:
				select_val = 0;
				break;
			case XK_Page_Up:
				select_val -= 4;
				break;
			case XK_Up:
				--select_val;
				break;
			case XK_Down:
				++select_val;
				break;
			case XK_Page_Down:
				select_val += 4;
				break;
			case XK_End:
				select_val = nchoices - 1;
				break;
			case XK_Return:
			case XK_KP_Enter:
				break;
			/* destroy dialog on extraneous keypresses */
			default:
				handled = 0;
				break;
			}
			if (!handled) {
				break;
			}
			if (select_val == choice) {
				ret = choice;
				break;
			}
		}
		else if (event.type == ButtonPress) {
			/* destroy dialog on click not within dialog */
			if (event.xbutton.x < 0 || event.xbutton.y < 0 ||
			    event.xbutton.x > width || event.xbutton.y > height)
				break;
			if (event.xbutton.button == Button1) {
				select_val = dialog_choice(event.xbutton.x, event.xbutton.y,
				                            width, height, pad, title_h, item_h);
				if (select_val < 0 || select_val == nchoices) {
					select_val = choice;
				}
				else {
					dragging = 1;
					click_val = select_val;
				}
			}
		}
		else if (event.type == ButtonRelease) {
			if (dragging && event.xbutton.button == Button1) {
				select_val = dialog_choice(event.xbutton.x, event.xbutton.y,
				                            width, height, pad, title_h, item_h);
				if (select_val == click_val) {
					ret = click_val;
					break;
				}
				if (select_val < 0 || select_val >= nchoices)
					select_val = click_val;
			}
			dragging = 0;
		}
		else if (event.type == MotionNotify) {
			if (!dragging) {
				select_val = dialog_choice(event.xbutton.x, event.xbutton.y,
				                            width, height, pad, title_h, item_h);
				if (select_val < 0 || select_val == nchoices) {
					select_val = choice;
				}
			}
		}
		else
		if (select_val >= nchoices)
			select_val = nchoices - 1;
		if (select_val < 0)
			select_val = 0;
		if (select_val != choice) {
			choice = select_val;
			XClearArea(dpy, window, 0, 0, 0, 0, True);
		}
	}while(1);

	free(text_w);
	free(text_h);
	free(text_x);
	free(text_y);

	XUngrabKeyboard(dpy, CurrentTime);
	XUngrabPointer(dpy, CurrentTime);
	XDestroyWindow(dpy, window);

	return choices[ret];
}
