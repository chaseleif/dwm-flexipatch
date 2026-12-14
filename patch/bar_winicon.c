#if BAR_WINICON_MAPPING
Picture
geticonpropbymap(Window win, unsigned int *picw, unsigned int *pich)
{
	XClassHint ch = { NULL, NULL };
	const char *path = NULL;
	size_t i;
	if (XGetClassHint(dpy, win, &ch)) {
		if (ch.res_name) {
			for (i=0;i<LENGTH(iconmap);++i) {
				if (!strcmp(ch.res_name, iconmap[i].match)) {
					path = iconmap[i].path;
					break;
				}
			}
			XFree(ch.res_name);
		}
		if (ch.res_class) {
			if (!path)
			for (i=0;i<LENGTH(iconmap);++i) {
				if (!strcmp(ch.res_class, iconmap[i].match)) {
					path = iconmap[i].path;
					break;
				}
			}
			XFree(ch.res_class);
		}
	}
	if (!path)
		return None;
	return iconloader_loadfromfile(path, ICONSIZE, picw, pich);
}
#endif // BAR_WINICON_MAPPING

Picture
geticonprop(Window win, unsigned int *picw, unsigned int *pich)
{
#if BAR_WINICON_MAPPING
	{
		Picture ret = geticonpropbymap(win, picw, pich);
		if (ret != None)
			return ret;
	}
#endif // BAR_WINICON_MAPPING
	int format;
	unsigned long n, extra, *p = NULL;
	Atom real;

	if (XGetWindowProperty(dpy, win, netatom[NetWMIcon], 0L, LONG_MAX, False, AnyPropertyType,
						   &real, &format, &n, &extra, (unsigned char **)&p) != Success)
		return None;
	if (n == 0 || format != 32) { XFree(p); return None; }

	unsigned long *bstp = NULL;
	uint32_t w, h, sz;
	{
		unsigned long *i; const unsigned long *end = p + n;
		uint32_t bstd = UINT32_MAX, d, m;
		for (i = p; i < end - 1; i += sz) {
			if ((w = *i++) >= 16384 || (h = *i++) >= 16384) { XFree(p); return None; }
			if ((sz = w * h) > end - i) break;
			if ((m = w > h ? w : h) >= ICONSIZE && (d = m - ICONSIZE) < bstd) { bstd = d; bstp = i; }
		}
		if (!bstp) {
			for (i = p; i < end - 1; i += sz) {
				if ((w = *i++) >= 16384 || (h = *i++) >= 16384) { XFree(p); return None; }
				if ((sz = w * h) > end - i) break;
				if ((d = ICONSIZE - (w > h ? w : h)) < bstd) { bstd = d; bstp = i; }
			}
		}
		if (!bstp) { XFree(p); return None; }
	}

	if ((w = *(bstp - 2)) == 0 || (h = *(bstp - 1)) == 0) { XFree(p); return None; }

	uint32_t icw, ich;
	if (w <= h) {
		ich = ICONSIZE; icw = w * ICONSIZE / h;
		if (icw == 0) icw = 1;
	}
	else {
		icw = ICONSIZE; ich = h * ICONSIZE / w;
		if (ich == 0) ich = 1;
	}
	*picw = icw; *pich = ich;

	uint32_t i, *bstp32 = (uint32_t *)bstp;
	for (sz = w * h, i = 0; i < sz; ++i) bstp32[i] = prealpha(bstp[i]);

	Picture ret = drw_picture_create_resized(drw, (char *)bstp, w, h, icw, ich);
	XFree(p);

	return ret;
}

void
drw_pic(Drw *drw, int x, int y, unsigned int w, unsigned int h, Picture pic)
{
	if (!drw)
		return;
	XRenderComposite(drw->dpy, PictOpOver, pic, None, drw->picture, 0, 0, 0, 0, x, y, w, h);
}

void
freeicon(Client *c)
{
	if (c->icon) {
		XRenderFreePicture(dpy, c->icon);
		c->icon = None;
	}
}

void
updateicon(Client *c)
{
	freeicon(c);
	c->icon = geticonprop(c->win, &c->icw, &c->ich);
}
