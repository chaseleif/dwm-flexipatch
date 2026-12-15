static uint32_t prealpha(uint32_t p) {
	uint8_t a = p >> 24u;
	uint32_t rb = (a * (p & 0xFF00FFu)) >> 8u;
	uint32_t g = (a * (p & 0x00FF00u)) >> 8u;
	return (rb & 0xFF00FFu) | (g & 0x00FF00u) | (a << 24u);
}

void iconloader_free(Picture icon) {
	if (icon != None)
		XRenderFreePicture(dpy, icon);
}

Picture
iconloader_loadfromfile(const char *path,
						unsigned int size, unsigned int *picw, unsigned int *pich)
{
	if (!path)
		return None;

	uint32_t *pixels = NULL;
	int w, h;
	unsigned int icw, ich;
	size_t i, count;
	Picture icon;

// IF FARBFELD
	{
		FILE *iconfile = fopen(path, "rb");
		if (!iconfile) {
			fprintf(stderr, "iconloader: unable to open \"%s\n", path);
			return None;
		}
		uint8_t header[16];
		if (fread(header, 1, sizeof(header), iconfile) != sizeof(header) ||
				memcmp(header, "farbfeld", 8) != 0) {
//			fprintf(stderr, "iconloader: \"%s\" not a farbfeld image\n", path);
			fclose(iconfile);
//			return None;
			goto loadimlib2file;
		}

		icw = w = ((uint32_t)header[8] << 24) |
							((uint32_t)header[9] << 16) |
							((uint32_t)header[10] << 8) |
							(uint32_t)header[11];
		ich = h = ((uint32_t)header[12] << 24) |
							((uint32_t)header[13] << 16) |
							((uint32_t)header[14] << 8) |
							(uint32_t)header[15];
		count = (size_t)w * (size_t)h;

		if (w < 1 || h < 1 ||
				(size_t)w > SIZE_MAX / (size_t)h ||
				count > SIZE_MAX / sizeof(uint32_t)) {
			fclose(iconfile);
			return None;
		}

		pixels = ecalloc(count, sizeof(uint32_t));
		for (i=0;i<count;++i) {
			uint8_t rgba[8];
			if (fread(rgba, 1, sizeof(rgba), iconfile) != sizeof(rgba)) {
				free(pixels);
				fclose(iconfile);
				fprintf(stderr, "iconloader: \"%s\" incomplete farbfeld file\n", path);
				return None;
			}

			uint32_t r = ((uint32_t)rgba[0] << 8 | rgba[1]) >> 8;
			uint32_t g = ((uint32_t)rgba[2] << 8 | rgba[3]) >> 8;
			uint32_t b = ((uint32_t)rgba[4] << 8 | rgba[5]) >> 8;
			uint32_t a = ((uint32_t)rgba[6] << 8 | rgba[7]) >> 8;

			pixels[i] = prealpha((a << 24) | (r << 16) | (g << 8) | b);
		}
		fclose(iconfile);

		if (w <= h) {
			icw = (unsigned int)((uint64_t)w * size / h);
			ich = size;
		}
		else {
			icw = size;
			ich = (unsigned int)((uint64_t)h * size / w);
		}
		if (!icw) icw = 1;
		if (!ich) ich = 1;

		*picw = icw;
		*pich = ich;

		icon = drw_picture_create_resized(drw, (char*)pixels,
																		(unsigned int)w, (unsigned int)h, icw, ich);
		goto loadedfarbfeld;
// FARBFELD
	}
// IMLIB
loadimlib2file:
	{
		DATA32 *data;
		Imlib_Image image = imlib_load_image(path);
		if (!image)
			return None;

		imlib_context_set_image(image);
		w = imlib_image_get_width();
		h = imlib_image_get_height();
		count = (size_t)w * (size_t)h;

		if (w < 1 || h < 1 ||
				(size_t)w > SIZE_MAX / (size_t)h ||
				count > SIZE_MAX / sizeof(uint32_t)) {
			imlib_free_image();
			return None;
		}

		data = imlib_image_get_data_for_reading_only();
		if (!data) {
			imlib_free_image();
			return None;
		}

		pixels = ecalloc(count, sizeof(uint32_t));
		for (i=0;i<count;++i) {
			pixels[i] = prealpha(data[i]);
		}

		if (w <= h) {
			icw = (unsigned int)((uint64_t)w * size / h);
			ich = size;
		}
		else {
			icw = size;
			ich = (unsigned int)((uint64_t)h * size / w);
		}
		if (!icw) icw = 1;
		if (!ich) ich = 1;
		*picw = icw;
		*pich = ich;

		icon = drw_picture_create_resized(drw, (char*)pixels,
																		(unsigned int)w, (unsigned int)h, icw, ich);

		imlib_free_image();
	}
loadedfarbfeld:
	free(pixels);
	return icon;
}

Picture
drw_picture_create_resized(Drw *drw, char *src, unsigned int srcw, unsigned int srch, unsigned int dstw, unsigned int dsth) {
	Pixmap pm;
	Picture pic;
	GC gc;

	if (srcw <= (dstw << 1u) && srch <= (dsth << 1u)) {
		XImage img = {
			srcw, srch, 0, ZPixmap, src,
			ImageByteOrder(drw->dpy), BitmapUnit(drw->dpy), BitmapBitOrder(drw->dpy), 32,
			32, 0, 32,
			0, 0, 0
		};
		XInitImage(&img);

		pm = XCreatePixmap(drw->dpy, drw->root, srcw, srch, 32);
		gc = XCreateGC(drw->dpy, pm, 0, NULL);
		XPutImage(drw->dpy, pm, gc, &img, 0, 0, 0, 0, srcw, srch);
		XFreeGC(drw->dpy, gc);

		pic = XRenderCreatePicture(drw->dpy, pm, XRenderFindStandardFormat(drw->dpy, PictStandardARGB32), 0, NULL);
		XFreePixmap(drw->dpy, pm);

		XRenderSetPictureFilter(drw->dpy, pic, FilterBilinear, NULL, 0);
		XTransform xf;
		xf.matrix[0][0] = (srcw << 16u) / dstw; xf.matrix[0][1] = 0; xf.matrix[0][2] = 0;
		xf.matrix[1][0] = 0; xf.matrix[1][1] = (srch << 16u) / dsth; xf.matrix[1][2] = 0;
		xf.matrix[2][0] = 0; xf.matrix[2][1] = 0; xf.matrix[2][2] = 65536;
		XRenderSetPictureTransform(drw->dpy, pic, &xf);
	} else {
		Imlib_Image origin = imlib_create_image_using_data(srcw, srch, (DATA32 *)src);
		if (!origin) return None;
		imlib_context_set_image(origin);
		imlib_image_set_has_alpha(1);
		Imlib_Image scaled = imlib_create_cropped_scaled_image(0, 0, srcw, srch, dstw, dsth);
		imlib_free_image_and_decache();
		if (!scaled) return None;
		imlib_context_set_image(scaled);
		imlib_image_set_has_alpha(1);

		XImage img = {
		    dstw, dsth, 0, ZPixmap, (char *)imlib_image_get_data_for_reading_only(),
		    ImageByteOrder(drw->dpy), BitmapUnit(drw->dpy), BitmapBitOrder(drw->dpy), 32,
		    32, 0, 32,
		    0, 0, 0
		};
		XInitImage(&img);

		pm = XCreatePixmap(drw->dpy, drw->root, dstw, dsth, 32);
		gc = XCreateGC(drw->dpy, pm, 0, NULL);
		XPutImage(drw->dpy, pm, gc, &img, 0, 0, 0, 0, dstw, dsth);
		imlib_free_image_and_decache();
		XFreeGC(drw->dpy, gc);

		pic = XRenderCreatePicture(drw->dpy, pm, XRenderFindStandardFormat(drw->dpy, PictStandardARGB32), 0, NULL);
		XFreePixmap(drw->dpy, pm);
	}

	return pic;
}
