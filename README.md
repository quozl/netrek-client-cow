# Netrek Client COW

This is a client for the multi-player game of Netrek.

Netrek is probably the first video game which can accurately be
described as a "sport".  It has more in common with basketball than
with arcade games or Quake.  Its vast and expanding array of tactics
and strategies allows for many different play styles; the best
players are the ones who think fastest, not necessarily the ones who
twitch most effectively.  It can be enjoyed as a twitch game, since
the dogfighting system is extremely robust, but the things that
really set Netrek apart from other video games are the team and
strategic aspects.  Team play is dynamic and varied, with roles
constantly changing as the game state changes.  Strategic play is
explored in organized league games; after 6+ years of league play,
strategies are still being invented and refined.

The game was created in 1988, and still has players, including some
people who have been playing for nearly as long as the game has
existed.

## Get Started

On Debian or Ubuntu, install the package `netrek-client-cow`;

```
sudo apt install netrek-client-cow
```

Start the game;

```
netrek-client-cow
```

You will see the list of servers;

![](01-netrek-server-list.png "netrek server list")

Mouse actions on the servers;

* left click, join with a server account,
* middle click, join as guest,
* right click, join as observer.

Keyboard keys.

* <kbd>r</kbd>, refresh the server list,
* <kbd>h</kbd>, show the help and tips,
* <kbd>q</kbd>, quit,

Mouse actions on the logo;

* left click, cycle through the action screenshots,

When you join a server, you may see this prompt;

![](02-continuum.png "netrek server login")

Create an account by typing a name.  Most people use an alias.

After this, you will see team selection;

![](03-teams.png "netrek server teams")

Most people join the second weakest team, in order to even things up.

Mouse actions on the team boxes;

* left click, join with default ship type,

Keyboard actions on the team boxes;

* <kbd>b</kbd> - join with a battleship,
* <kbd>c</kbd> - join with a cruiser, the default,
* <kbd>a</kbd> - join with an assault ship,
* <kbd>d</kbd> - join with a destroyer,
* <kbd>s</kbd> - join with a scout,
* <kbd>o</kbd> - join with a outpost, star base; requires rank and team capacituy,

After this, you will see your ship in the centre, with any other ships and planets nearby;

![](04-ships.png "netrek server ships")

## Mouse

* left click, fire a torpedo toward the pointer,
* middle click, fire a phaser toward the pointer,
* right click, turn the ship toward the pointer,

## Keys

* <kbd>q</kbd> - self destruct and quit,
* <kbd>"</kbd> - toggle fullscreen mode,
* <kbd>h</kbd> - show help window,

## Frequently Asked Questions

### Local server

See [netrek-server](https://github.com/quozl/netrek-server) for how to set up a local server.  Once started, the server will be shown in the server list.

### Lag when many ships nearby

Graphics load can exceed capacity.  The game does not detect this.

Try lowering the updates per second, either;

* <kbd>O</kbd>, then left click on the updates per second to reduce, or;
* add `updatespersec: 10` to a file `.netrekrc` in your home directory.

### Fullscreen mode is blank

Some displays cannot handle the resolution.  Press <kbd>"</kbd> again to turn off fullscreen mode.

### Fullscreen mode not available over ssh

The X server only allows video mode changes from programs on its own machine.  When the display is forwarded by ssh, <kbd>"</kbd> shows "Full screen mode not available here."

### Display left shifted, or fullscreen no longer changes resolution

If the game is killed while in fullscreen mode, the display is left at 1024x768.  Setting the resolution again with `xrandr` fixes the picture, but the X server keeps its own record of the video mode and viewport, which `xrandr` does not update.  The picture may stay shifted up and to the left, and in older versions of the game <kbd>"</kbd> no longer changes the resolution.

The game puts that record back to match the screen when fullscreen mode is next turned on.  `vidmode-reset` does the same without starting the game.  Build and run it on the machine the display is attached to, as the X server refuses video mode changes from other machines:

```sh
cc -o vidmode-reset vidmode-reset.c -lX11 -lXxf86vm
./vidmode-reset
```

`./vidmode-reset -n` shows the state without changing it.

### Large displays

`--scale N` (1 to 8) or `--scale auto` makes the whole game window N times larger.  The game layout is unchanged: text and ships are magnified, so the game looks the same, only bigger.  `auto` picks the largest whole multiple of 1024x768 that fits the display.  The scale is passed to a server started from the server list.

The mouse is not scaled.  The pointer moves in screen pixels, so at scale 2 it needs twice the movement for the same tactical distance, and at scale 4 four times.  A faster pointer setting in your desktop compensates.

Scaling works on X11 when the X server supports XRender (almost always).  On SDL2 builds it is handled by the SDL2 backend.

### No sounds

No sounds are included.  A set of sounds has been available, but the copyright and license is unknown, so they are not in the source package.

If you can help with new sounds, please contact us.

## For developers

### Dependencies

Quick install;

```
sudo apt install libx11-dev libxt-dev libxxf86vm-dev \
    libimlib2-dev \
    libsdl-mixer1.2-dev libsdl1.2-dev \
```

* X11 client-side library is used for drawing on the display, input from keyboard and mouse,
* X11 XFree86 video mode extension library is used for changing display resolution,
* X11 toolkit intrinsics library is used by configure.ac, but not by the source,
* Imlib2 is used for reading PNG imagery and making screenshots,
* Simple DirectMedia Layer 1.2 is used for sounds, but sounds are not included in the source.

### Building

```
sh autogen.sh
./configure
make
```

