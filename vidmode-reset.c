/*
 * vidmode-reset.c -- put the X server's XFree86-VidMode state back to
 * match the desktop, after a full screen client has left it wrong.
 *
 * Full screen mode on X11 switches the video mode, and moves the viewport
 * to the game window, with the XFree86-VidMode extension.  If the client
 * ends without switching back, the display is left in that mode.  Setting
 * the resolution again with xrandr fixes the display, but the extension
 * keeps its own record of the current mode and viewport, which xrandr
 * does not update.  The picture may then stay shifted by the viewport, and
 * the next full screen client takes the stale mode to be the one to
 * return to, so that full screen no longer changes the resolution.
 *
 * This tool switches the extension to the mode that matches the size of
 * the screen, if its record of the current mode differs, and moves the
 * viewport to 0,0.  With -n it only shows the state.
 *
 * Compile with something like:
 * cc -o vidmode-reset vidmode-reset.c -lX11 -lXxf86vm
 *
 * Usage: vidmode-reset [-n] [-d display]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/extensions/xf86vmode.h>

static int error_base;

static int error(Display *d, XErrorEvent *e)
{
  char text[160];

  if (e->error_code == error_base + XF86VidModeClientNotLocal) {
    fprintf(stderr, "vidmode-reset: the X server only allows video mode "
            "changes from its own machine, so run this there\n");
  } else {
    XGetErrorText(d, e->error_code, text, sizeof(text));
    fprintf(stderr, "vidmode-reset: X error: %s\n", text);
  }
  exit(1);
}

static void show(Display *d, int screen)
{
  XF86VidModeModeLine line;
  int dotclock, x, y;

  if (!XF86VidModeGetModeLine(d, screen, &dotclock, &line) ||
      !XF86VidModeGetViewPort(d, screen, &x, &y)) {
    fprintf(stderr, "cannot read video mode or viewport\n");
    exit(1);
  }
  printf("screen %dx%d, video mode %dx%d, viewport %d,%d\n",
         DisplayWidth(d, screen), DisplayHeight(d, screen),
         line.hdisplay, line.vdisplay, x, y);
  fflush(stdout);
}

int main(int argc, char **argv)
{
  char *name = NULL;
  int dry = 0, screen, major, minor, dotclock, count, i, x, y, width, height;
  int event_base;
  Display *d;
  XF86VidModeModeLine line;
  XF86VidModeModeInfo **list, *mode = NULL;

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "-n") == 0)
      dry = 1;
    else if (strcmp(argv[i], "-d") == 0 && i + 1 < argc)
      name = argv[++i];
    else {
      fprintf(stderr, "usage: %s [-n] [-d display]\n", argv[0]);
      return 2;
    }
  }

  d = XOpenDisplay(name);
  if (d == NULL) {
    fprintf(stderr, "%s: cannot open display %s\n", argv[0], XDisplayName(name));
    return 1;
  }
  screen = DefaultScreen(d);
  if (!XF86VidModeQueryExtension(d, &event_base, &error_base) ||
      !XF86VidModeQueryVersion(d, &major, &minor)) {
    fprintf(stderr, "%s: no XFree86-VidMode extension\n", argv[0]);
    return 1;
  }
  XSetErrorHandler(error);
  show(d, screen);
  if (dry)
    return 0;

  /* find the mode matching the screen, preferring the same timing */
  width = DisplayWidth(d, screen);
  height = DisplayHeight(d, screen);
  if (!XF86VidModeGetModeLine(d, screen, &dotclock, &line) ||
      !XF86VidModeGetAllModeLines(d, screen, &count, &list)) {
    fprintf(stderr, "%s: cannot read video modes\n", argv[0]);
    return 1;
  }
  for (i = 0; i < count; i++)
    if (list[i]->hdisplay == width && list[i]->vdisplay == height &&
        (mode == NULL || list[i]->dotclock == (unsigned int) dotclock))
      mode = list[i];

  if (line.hdisplay != width || line.vdisplay != height) {
    if (mode == NULL) {
      fprintf(stderr, "%s: no video mode of %dx%d to switch to\n",
              argv[0], width, height);
    } else {
      printf("switching video mode to %dx%d\n", width, height);
      fflush(stdout);
      XF86VidModeSwitchToMode(d, screen, mode);
    }
  }

  if (XF86VidModeGetViewPort(d, screen, &x, &y) && (x != 0 || y != 0)) {
    printf("moving viewport to 0,0\n");
    fflush(stdout);
    XF86VidModeSetViewPort(d, screen, 0, 0);
  }

  XSync(d, False);
  show(d, screen);
  XFree(list);
  XCloseDisplay(d);
  return 0;
}
