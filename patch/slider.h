static struct {
	int (*chkbox_fn)(void);
	int (*val_fn)(long);
}slider_callback;
static long slider_value(int y, int top, int height, long min, long max);
static void run_slider(int x, int y, long val, long min, long max, int chkbox_state);
