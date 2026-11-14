# Recording and Playback

The client can record a game to a file and later play it back without
a server.  Playback uses the normal game windows: tactical, galactic,
dashboard, player list and messages.  It adds controls for speed, pause,
single-step, reverse, jumping to a frame and taking snapshots.

Both features are compiled in when `RECORDGAME` is defined.  It is
always defined by `config.h.in`.

## Recording a game

```sh
netrek-client-cow --server HOST -f game.rec
```

`-f file` opens `file` for writing when the client starts.  An existing
file is overwritten.  From then until the client exits, every packet the
server sends is appended to the file, exactly as it arrived.

* Recording starts at connection, so the file begins with the feature
  negotiation, MOTD, login and outfit packets.  It covers the whole
  session, including deaths and re-entries.
* Packets from both TCP and UDP are recorded, in the order the client
  handled them.  UDP packets that were dropped for arriving out of
  order are not recorded, apart from their sequence packets.
* Nothing the client sends is recorded, and there are no timestamps.
* The recording holds the updates the server actually sent.  If the
  display lags during the game, the client asks the server for fewer
  updates, printing `redraw: visual latency ... drop to N ups` on
  standard error.  From then on the recording has only N frames per
  second of game time, and playback looks jerky at any speed.  Playback
  itself never steps down.
* The file is written through stdio and closed when the client quits.
  If the client is killed or crashes, the last buffer is lost (up to
  4 KiB), and the file ends on a 4096-byte boundary, perhaps part way
  through a packet.

The file is created when the game starts, and `recording to file` is
printed on standard error.

With no server named (no `--server`, `-h` or `server:` in
`.netrekrc`), the client shows the server list.  Each game started from
the list is played by a new process, and those games may run at the
same time.  So each game records to its own file.  The first goes to
the name given, and later ones to the name with `.2`, `.3`, and so on
appended.

`-f` combines with the other connection options, such as `--port`,
`-s`, `--fast-guest` and `--scale`.

## Playing back a game

```sh
netrek-client-cow -F game.rec
netrek-client-cow --scale 2 -F game.rec
netrek-client-cow -r my.netrekrc -F game.rec
```

`-F file` plays the recording.  No network connection is made.
Options that still apply in playback:

| Option | Effect in playback |
|---|---|
| `--scale N\|auto` | Display scale, as in normal play.  The `scale:` default in `.netrekrc` is also honoured. |
| `-r file` | Use a different defaults file (keymap, `FullScreen`, window placement, etc.). |
| `-d display` | X display to use. |
| `--small-screen` | 800x600 layout. |
| `-l file` | Append messages to a log file. |
| `-D` | Debug: print the type of every packet read. |

When the index files exist (see [Indexing](#indexing-a-recording-for-fast-jumps)),
they are loaded.  When they are missing, the client prints two harmless
`No such file or directory` errors for `game.rec.idx` and
`game.rec.cxt`.  Jumps then work by fast-forwarding from the start.

### What is shown

The view starts from the recording player's ship.  Playback differs
from live play:

* All planets are shown with their owner's colour and details, as if
  scouted.  Only what the server sent is known, though.
* Fully cloaked ships are drawn as if they were your own.
* Mouse clicks in the tactical and galactic windows are ignored.
* Recorded messages and warnings appear as they did in the game.  New
  warnings, such as "Full screen mode toggled.", share the warning line
  with them and may be overwritten quickly.

Status lines from playback (`sequence #N`, `Jumping..`, `End of file.`,
etc.) are printed to the terminal's standard output, not to the game
windows.

### Frames and speed

A *frame* is everything up to and including the next sequence packet
(`SP_SEQUENCE`, `SP_SC_SEQUENCE` or `SP_S_SEQUENCE`).  That makes one
frame per server update.  A recording's frame rate is therefore the
updates per second the client used while recording, for example 10 or
25.  Frames are numbered from 1 at the start of the file.  That number
is what `=` prints and what `j` jumps to.  It is not the sequence
number inside the packet.

Speed is set as a delay between frames, not as a frame rate.  The real
rate also depends on how long drawing takes.  The default delay is
200 ms (key `3`).  That is half speed for a 10 ups recording, and a
fifth of real time for 25 ups.  Real time is about key `4` for 10 ups,
and between `5` and `6` for 25 ups.

### Keys

These keys work in any game window.  They are matched after `.netrekrc`
keymap translation, except Backspace and Return.  If your keymap remaps
one of these keys, playback sees the remapped character.

| Key | Action |
|---|---|
| <kbd>0</kbd> | Pause.  The display keeps refreshing about 10 times a second. |
| <kbd>Space</kbd> | When paused, resume playing forward.  When playing, play one more frame and then pause. |
| <kbd>Return</kbd> | Step forward one frame, then pause. |
| <kbd>Backspace</kbd> | Step back one frame, then pause. |
| <kbd>)</kbd> | Play forward. |
| <kbd>(</kbd> | Play in reverse at the current speed. |
| <kbd>1</kbd> ... <kbd>8</kbd> | Frame delay 800, 400, 200, 100, 50, 25, 12.5, 6.25 ms. |
| <kbd>9</kbd> <kbd>!</kbd> <kbd>@</kbd> <kbd>#</kbd> <kbd>%</kbd> | No delay: as fast as possible. |
| <kbd><</kbd> | Halve the delay (faster). |
| <kbd>></kbd> | Double the delay (slower).  Has no effect at zero delay; use a number key. |
| <kbd>R</kbd> | Rewind to the start, set the frame number to 0 and play forward.  Game state is not cleared first. |
| <kbd>j</kbd> | Jump: pause, then type a frame number (up to 6 digits, echoed on standard output) and press <kbd>Return</kbd>.  Playback pauses at that frame. |
| <kbd>J</kbd> | While typing a jump, cancel it. |
| <kbd>=</kbd> | Print the current frame number on standard output. |
| <kbd>l</kbd> | Lock the view onto the player nearest the pointer (tactical or galactic window). |
| <kbd>;</kbd> | Move the view to the planet nearest the pointer.  See [Known issues](#known-issues). |
| <kbd>s</kbd> | Toggle snapshots: write the tactical window to `netrek-000.png`, `netrek-001.png`, ... |
| <kbd>"</kbd> | Toggle full screen mode. |
| <kbd>i</kbd> <kbd>I</kbd> | Show information about the object under the pointer. |
| <kbd>?</kbd> | Toggle between the single review window and separate message windows. |
| <kbd>q</kbd> <kbd>Q</kbd> | Quit immediately. |

Every other key is ignored.

While paused, the speed keys (<kbd>1</kbd>–<kbd>9</kbd>, <kbd>!</kbd>
<kbd>@</kbd> <kbd>#</kbd> <kbd>%</kbd>, <kbd><</kbd>, <kbd>></kbd>),
<kbd>s</kbd>, and <kbd>J</kbd> outside a jump also resume forward play.
A jump can only be finished by a non-digit key that playback accepts;
<kbd>Return</kbd> is the natural one.  Cancelling a jump with
<kbd>J</kbd> resumes forward play, even if playback was paused before
<kbd>j</kbd>.

At the end of the file, `End of file.` is printed and playback pauses.
From there, <kbd>Backspace</kbd> or <kbd>(</kbd> goes back, and
<kbd>R</kbd> starts again.

### Reverse playback

Reverse playback is reconstructive.  While playing forward, the client
notes the file offset of each packet that updated each item of game
state: each player's position, flags, fuel, kills and so on, each torp,
plasma and planet, and the galaxy status.  To step back one frame, it
re-reads the most recent packet for every item as of the previous frame.

Limits:

* Only frames that were played forward since the last start, rewind or
  jump can be reversed.  <kbd>R</kbd> and <kbd>j</kbd> reset the table.
* Messages are not reversed.
* The table grows by 8 bytes per item updated per packet, and is kept
  for the whole session.

### Snapshots

<kbd>s</kbd> toggles snapshot mode, printing `toggle-snap` on standard
error.  While it is on, one PNG of the tactical window is written to
the current directory on every pass of the playback loop.  That is one
per frame while playing, and about ten a second while paused.  Each file
name is printed on standard error (`camera_snap: netrek-012.png`).
Numbering starts at 000 in each run, so existing files are overwritten.

On X11, snapshots need the `CAMERA` build option (on by default) and
Imlib2.  The image is the size the window has on screen: 500x500 at
scale 1, and 1000x1000 at `--scale 2`.

The PNG has an alpha channel that is all zero, so many viewers show
the image as blank or white.  Remove the alpha channel to see it:

```sh
convert netrek-012.png -alpha off frame-012.png
```

### Full screen

<kbd>"</kbd> works in playback as it does in a game.  On X11 it needs
the XFree86-VidMode extension, unless `FullScreen: on` is set in
`.netrekrc`.  Without either, the warning line shows "Full screen mode
not available here."  With `--scale N`, the window keeps its scaled
size (1024N x 768N), and the video mode search looks for a mode of that
size.

## Indexing a recording for fast jumps

Jumping without an index replays the file from the start up to the
target frame.  An index lets a jump start near the target:

```sh
netrek-client-cow -Fi game.rec
```

The `i` must come straight after `F`.  This opens the windows (an X
display is still needed), reads the whole recording as fast as it can,
and writes two files next to it.  It prints `Indexed N sequences.`
every 1000 frames, then exits at the end of the file.  If the
recording is replaced, run it again; a stale index sends jumps to the
wrong places.

As a side effect, `-Fi` is also parsed as the separate option `-i`,
so `Ignoring signals SIGSEGV and SIGBUS` is printed.  This is harmless
in playback.

### `game.rec.idx`: text index

One line every 100 frames:

```
frame,offset,context
```

| Field | Meaning |
|---|---|
| `frame` | Frame number: 100, 200, 300, ... |
| `offset` | Byte offset in the recording of the first packet of that frame, i.e. just after the previous sequence packet. |
| `context` | Number of packets in the `.cxt` file that were recorded before `offset`. |

For example, from a 381-frame recording:

```
100,17368,211
200,23184,219
300,29068,224
```

### `game.rec.cxt`: context packets

A copy of every *context* packet in the recording, in order.  The
format is the same as the recording.  These packets carry state that
changes rarely, so a jump has to replay them rather than rely on recent
frames.  They are the types listed in `PB_CONTEXT` in `packets.h`:

`SP_FEATURE`, `SP_STATUS`, `SP_PL_LOGIN`, `SP_PLAYER_INFO`,
`SP_PSTATUS`, `SP_KILLS`, `SP_S_KILLS`, `SP_PLANET`, `SP_S_PLANET`,
`SP_PLANET_LOC`, `SP_S_STATS`.

### How a jump uses the index

To jump to frame *T*:

1. Pick the base frame *B* = ⌊*T*/100⌋ × 100 − 100.  The extra 100
   frames before the target pick up recent state, such as cloaking and
   armies carried.  If *B* is before the first index line, or there is
   no index, start from the beginning of the file instead.  If *B* is
   past the last index line, use the last line.
2. Replay the first `context` packets of the `.cxt` file.
3. Seek the recording to `offset`, and read frames without drawing until
   frame *T*.
4. Pause.

## Recording file format

A recording is the server-to-client packet stream, stored as raw bytes.
There is no file header, framing, length prefix or timestamp.  Packets
are in network byte order, laid out as the structures in `packets.h`.

The first byte of each packet is its type.  The length comes from the
client's packet table, `handlers[]` in `socket.c`:

* Most types have a fixed size, the `sizeof` of their packet structure.
* The short-packet types with size `-1` are variable: `SP_S_MESSAGE`,
  `SP_S_WARNING`, `SP_S_PLAYER`, `SP_S_TORP`, `SP_S_TORP_INFO`,
  `SP_S_PLANET`, `SP_S_PHASER` and `SP_S_KILLS`.  Their length is
  calculated by `getvpsize()` from bytes in the packet header.  For
  `SP_S_PLAYER`, it also depends on the negotiated short-packet version.

The reader, `pb_dopacket()` in `playback.c`, works like this:

1. Read 4 bytes.
2. Look up the size for the type.  If it is variable, read 4 more bytes
   for `SP_S_MESSAGE` (its length is in byte 4), then call
   `getvpsize()`.
3. Read the rest of the packet.
4. Call the normal packet handler, just as for a live server.

Because the stream includes the server's `SP_FEATURE` and `SP_S_REPLY`
packets, playback switches to the same features and short-packet mode
the recording client used.  This happens automatically as those packets
are replayed.

The start of a recording looks like this:

```
00000000: 3c53 0000 0000 0001 4645 4154 5552 455f  <S......FEATURE_
00000010: 5041 434b 4554 5300 0000 0000 0000 0000  PACKETS.........
   ...
00000058: 3c53 0000 0000 0032 4650 5300 0000 0000  <S.....2FPS.....
   ...
000000b0: 3c53 0000 0000 0019 5550 5300 0000 0000  <S......UPS.....
   ...
00000108: 0b00 0000 5765 6c63 6f6d 6520 746f 206e  ....Welcome to n
```

These are three 88-byte `SP_FEATURE` (type 60, `0x3c`) packets:
`FEATURE_PACKETS` = 1, `FPS` = 50 and `UPS` = 25.  The first `SP_MOTD`
(type 11, `0x0b`) packet follows.

These were the most common packets in a recording of about 30 seconds
against practice robots, at 25 updates per second:

| Type | Name | Count | Notes |
|---|---|---|---|
| 45 | `SP_S_PLAYER` | 1239 | Player positions, variable length |
| 18 | `SP_FLAGS` | 766 | Player flags |
| 29 | `SP_SEQUENCE` | 725 | One per update: marks the end of each playback frame |
| 47 | `SP_S_TORP` | 659 | Torpedo positions, variable length |
| 20 | `SP_PSTATUS` | 44 | Player status |
| 22 | `SP_HOSTILE` | 42 | War and peace |
| 26 | `SP_PLANET_LOC` | 40 | Planet names and positions |
| 2 | `SP_PLAYER_INFO` | 36 | Player ship type and team |
| 57 | `SP_S_PHASER` | 36 | Phasers, variable length |
| 60 | `SP_FEATURE` | 26 | Feature negotiation |
| 11 | `SP_MOTD` | 25 | Message of the day |

A recording is tied to the wire format, not to a particular build.  Any
client whose `handlers[]` sizes match the protocol can read it.

## Known issues

* **`;` straight after `l` goes to the wrong place.**  `pblockplanet()`
  writes the planet's coordinates into the view object before switching
  the view to the dummy viewpoint.  When the view is locked on a player,
  that player is drawn at the planet until the next update for them.
  The view goes to wherever the dummy viewpoint was last, which at first
  is the centre of the galaxy.  Press <kbd>;</kbd> a second time to
  reach the planet.
* **Recordings are trusted.**  `pb_dopacket()` does not check the type
  byte or the calculated size.  The live reader in `readFromServer()`
  does check both.  A corrupt or crafted file can make playback call a
  NULL handler (type 0), index past `handlers[]` (type above 62), or
  overflow its 324-byte packet buffer.  For example, an `SP_S_PLAYER`
  with a big header can claim up to 1032 bytes.  Only play recordings
  you trust.
* **Snapshot alpha.**  Snapshot PNGs have an all-zero alpha channel (see
  [Snapshots](#snapshots)).
* **Closing the window does not quit.**  On X11 the window is hidden,
  and the close event sends a quit request to a server.  There is no
  server in playback, so the client keeps running with no window, and
  <kbd>q</kbd> can no longer be pressed.  Stop it with Ctrl-C in the
  terminal.  Use <kbd>q</kbd> to quit instead of closing the window.

## Where it lives in the code

| File | What |
|---|---|
| `main.c` | `-f`, `-F` and `-Fi` option parsing; calls `pbmain()` or `cowmain()`. |
| `cowmain.c` | Opens the recording for `-f`.  `terminate()` closes it.  `applyScale()` is shared with playback. |
| `parsemeta.c` | Passes `-f` on to games started from the server list, numbering the files. |
| `socket.c` | `readFromServer()` writes each packet to `recordFile`.  `handlers[]` gives packet sizes.  `sock == -1` stops packets being sent in playback. |
| `playback.c` | `pbmain()` sets up and runs the playback loop.  `pbsetspeed()` handles playback keys.  `readFromFile()` reads frames and jumps.  `pb_dopacket()` reads packets.  The index code and reverse playback (`rpb_*`) are here too. |
| `redraw.c` | `intrupt()` calls `readFromFile()` instead of `readFromServer()` while `playback` is set. |
| `input.c` | `keyaction()` filters keys during playback. |
| `data.h` | `playback` state: `PL_PAUSE`, `PL_FORWARD`, `PL_REVERSE`. |
| `packets.h` | `PB_CONTEXT()`: packet types copied to the `.cxt` file. |
| `camera.c` | Snapshot PNG writer, X11 only. |

The playback loop in `pbmain()`, once per pass:

1. Handle pending window events (keys, exposes).
2. `intrupt()`: read one frame (or reverse one frame), then redraw.
3. `W_Flush()`.
4. Sleep for the frame delay, unless single-stepping.
5. Take a snapshot if snapshot mode is on.
