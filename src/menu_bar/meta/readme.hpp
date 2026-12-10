// ==WindhawkModReadme==
/*
# Mac Island & Dock

**English** | [Português](#português)

Made in Brazil by **caliberda** · bugs: only [an issue on
GitHub](https://github.com/ramensoftware/windhawk-mods/issues/new?labels=mod-bug&title=%5BMac%20Island%20%26%20Dock%5D%20&body=Mod%20author%3A%20%40cesarkali%0A%0A) · Instagram [@cesar.kali](https://www.instagram.com/cesar.kali) ·
[caliberda.com.br](https://caliberda.com.br) · every option explained:
[island.caliberda.com.br](https://island.caliberda.com.br)

**No new features after 3.4.1:** the island already does what it set
out to do. This version still brings two small options that were already
done, and the next ones bring bug fixes only. Bug reports are as welcome as
ever.

The top of macOS and the iPhone's Dynamic Island on Windows 11: an island at
the top of the screen with the clock, a control center, your notifications
and what's playing, and, if you want it, a dock like the one on macOS
instead of the taskbar.

![The island at the top of the screen opening: a message, the apps, the control center, what's playing and Faísca](https://i.imgur.com/stXnZQj.gif)

**On this page:** [What it does](#what-it-does) ·
[Getting started](#getting-started) · [What's new](#whats-new-in-341) ·
[Screenshots](#screenshots) · [The island in detail](#the-island-in-detail) ·
[The dock](#the-dock-in-detail) · [Compatibility](#compatibility) ·
[Good to know](#good-to-know) · [Not planned](#not-planned-and-why) ·
[Contact](#contact) · [Português](#português)

## What it does

| | |
| :--- | :---: |
| **The island**: always at the top, as a pill, notches like a MacBook's, or a full bar like macOS'. A click on an item opens its panel under it (your apps, controls, music, settings), like a second dock. It minimizes to a thin line and comes back when the mouse reaches it. | ![The styles](https://i.imgur.com/pCMrBuM.gif) |
| **Notifications**: new ones drop out of the pill (answer messages right there), apps with unread ones show on it with their count, and the bell keeps the list. | ![A notification in the pill](https://i.imgur.com/e1psOKQ.gif) |
| **Control center**: Wi-Fi, Bluetooth, the sound of each app, brightness, "Do not disturb", night light and more, like on macOS; edit it like on the iPhone. | ![The control center](https://i.imgur.com/a63MaEx.gif) |
| **Everything else on the pill**, each one optional: what's playing, a calendar with your agendas, the weather, notes, tasks, folders, wallpapers, the computer's usage, updates, virtual desktops, the keyboard's language, privacy indicators, komorebi... | ![Some of the panels](https://i.imgur.com/Q7a2g94.png) |
| **Faísca** (optional, her own tab): a little light that lives on the pill. Her eyes follow the mouse, she reacts to notifications, downloads and songs, dances with the music and has her own panel with games. | ![Faísca reacting on the pill](https://i.imgur.com/6GRrarE.gif) |
| **The dock** (optional): a dock like macOS' instead of the taskbar, or the Windows taskbar made transparent with only its apps. | ![The dock](https://i.imgur.com/bKiXvzS.gif) |
| **Make it yours**: colors (your own, or the app in front's), glass, sizes, a place and icons per app, profiles, one island on each monitor. | ![Colors](https://i.imgur.com/GJdJDI8.png) |

## Getting started

1. Install it: the island shows at the top of the screen.
2. Right-click the island and click the gear under it: all its options are
   there.
3. **Arrange the pill**: in the settings, drag the icons in the island's
   preview at the top of the tabs to change their order on the pill (with
   notches, drag one to another notch). The island changes as you drag. On
   the island itself, hold Ctrl and drag an item.
4. This page's "Settings" tab chooses the taskbar: the dock (Windows 11
   only), the transparent one, or Windows' own.

Everything the mod does, in detail, is below.

## What's new in 3.4.1

A lighter mod with fixes and two new options: after a full review of the
code, the mod has about 7,300 fewer lines than 3.4.

* **Lighter to install and update**: Windhawk needs about 60 MB less
  memory to build the mod.
* **The calendar** shows all of your own events of a day, the list
  scrolling (4 before).
* **AI limits on the pill**: choose which of Claude Code's and Codex's
  limits the pill shows (the closest to its limit, the 5-hour session, the
  week or both, side by side) and what each shows (the use, the time left
  or both); Apps and tools tab, under AI usage.
* **Faísca on the hidden island**: a slider moves her away from the
  screen's edge, so she and her glow fit on the screen (Faísca section).
* **What's new** keeps this version and the one before; each earlier
  version is a button that opens its notes on the mod's site.
* **A middle click on the bell** turns Do not disturb on or off on every
  island at once.
* **Fixed**: small problems in alarms, song lyrics, the weather, updates,
  online calendars, notes and folders on two monitors, backups and the
  dock, found in the review.
* **Fixed**: the island no longer freezes when a network folder stops
  answering or when you copy something very large (like many cells in
  Excel).
* **Fixed**: on the dock, turning off the dots under open apps works again
  (the transparent taskbar has none).
* **Fixed**: an emoji in the island's text boxes is erased and stepped over
  as one character.
* **Fixed**: What's playing shows the icon and the volume slider of apps
  that give Windows an ID of their own, like Eclipse or Telegram (#7959).
* **Fixed**: an app's number on the island no longer counts the
  notifications you already cleared or dismissed on the island (#7910).
* **Fixed**: explorer no longer crashes when you switch virtual desktops
  right as the taskbar shows or hides (#8087).
* **Fixed**: "Windows taskbar, only the apps" with the island off keeps the
  taskbar's clock and tray icons (#8052).
* **Fixed**: clicking an app's tray icon on the island no longer moves the
  app's own window under the island, and in the tray grid its menu opens
  downward (#8103).
* **Fixed**: two tray icons from the same program, like two AutoHotkey
  scripts, are no longer mixed up on the island: each opens its own menu
  (#8250).
* **Fixed**: notifications from apps like Unigram no longer show
  a CDATA tag in their text, and clicking one from an app that isn't in the
  Start menu opens the island's list instead of a Windows error.
* **Fixed**: "The bar's inner corners" is dimmed, with the reason and a
  button to change it, when the Liquid Glass or an always see-through bar
  is on, since neither shows them.
* **Fixed**: the bubble of a dimmed choice names the option ("To use “The
  bar's inner corners”, change:") instead of "this".
* **On Windows' new taskbar**, where the dock doesn't work yet, the island
  says so once instead of the dock just not showing up (#7792).

The last two versions are in the island's settings (What's new tab), with
a button for each earlier one; every version's list, with every fix, is on
[island.caliberda.com.br](https://island.caliberda.com.br/#news).

## Screenshots

| The calendar | What's playing | Notifications |
| :---: | :---: | :---: |
| ![The calendar](https://i.imgur.com/IU85vJ4.png) | ![What's playing](https://i.imgur.com/wzCKwo3.png) | ![Notifications](https://i.imgur.com/nmcC43L.png) |
| **The weather** | **Notes** | **Tasks** |
| ![The weather](https://i.imgur.com/5fxH29Y.png) | ![Notes](https://i.imgur.com/Qj0NbXp.png) | ![Tasks](https://i.imgur.com/29Jdwf7.png) |
| **Updates** | **The processor's use** | **Power** |
| ![Updates](https://i.imgur.com/sL5ksJc.png) | ![The processor's use](https://i.imgur.com/Vl5mLv0.png) | ![Power](https://i.imgur.com/lvMsIua.png) |
| **Faísca's panel** | **AI usage from your files** | **A code to copy** |
| ![Faísca's panel: how she is and why, her last reactions, Cuddle and Play](https://i.imgur.com/AuztcdJ.png) | ![AI usage showing services read from JSON files, each with its name and icon](https://i.imgur.com/I7r2msI.png) | ![A notification with a code, its Copy code and Open buttons](https://i.imgur.com/HIKMw4K.png) |

| The island's settings | Keyboard shortcuts |
| :---: | :---: |
| ![The island's settings](https://i.imgur.com/EXo5l1R.png) | ![Keyboard shortcuts](https://i.imgur.com/q75V4Sm.png) |

The control center and the Recycle Bin, and the island's settings, tab by tab:

| The control center | The Recycle Bin |
| :---: | :---: |
| ![The control center](https://i.imgur.com/e2VBmC6.png) | ![The Recycle Bin](https://i.imgur.com/j7dcxSC.png) |

| Style | Look | Icons |
| :---: | :---: | :---: |
| ![Style](https://i.imgur.com/EXo5l1R.png) | ![Look](https://i.imgur.com/rKfIBeT.png) | ![Icons](https://i.imgur.com/3QcjQiK.png) |
| **Apps and tools** | **Notifications** | **What's new** |
| ![Apps and tools](https://i.imgur.com/ySV5Stq.png) | ![Notifications](https://i.imgur.com/gbRMYKm.png) | ![What's new](https://i.imgur.com/4m8yQhn.png) |

The other apps' tray icons: their list open, and opening:

![The tray icons' list open](https://i.imgur.com/Xt2pVE9.png)

![The tray icons' list opening](https://i.imgur.com/ulHZh2A.gif)

Or as a grid under the pill:

![The tray icons as a grid under the pill](https://i.imgur.com/KbdLN4p.png)

The styles: the pill, the Fixed style (the pill keeping its room, so
maximized windows stop beside it) and the bar, at the top of the screen:

![The pill](https://i.imgur.com/9eLqY38.png)

![The Fixed style](https://i.imgur.com/hndh6lx.png)

![The bar style](https://i.imgur.com/EkIJ4Zl.png)

The Fixed style's notches: three, three with the curves at 200%, at the
corners, and one in the middle; a notification coming out of the notch with
the bell; and the notches hiding together as one line:

![Three notches](https://i.imgur.com/iJUrPeu.png)

![Three notches, curves at 200%](https://i.imgur.com/YBNVGef.png)

![Notches at the corners](https://i.imgur.com/oglSDoR.png)

![One notch in the middle](https://i.imgur.com/NxwTVFC.png)

![A notification out of the notch with the bell](https://i.imgur.com/VaSHYWf.gif)

![The notches hiding together as one line](https://i.imgur.com/w5CG2rN.gif)

| Colors | |
| :--- | :---: |
| Black | ![Black](https://i.imgur.com/AQKn4nY.png) |
| Graphite | ![Graphite](https://i.imgur.com/J7r7GeH.png) |
| Light | ![Light](https://i.imgur.com/B6lsL49.png) |
| The Windows accent color | ![Accent color](https://i.imgur.com/Ilr8YHB.png) |
| Glass | ![Glass](https://i.imgur.com/kAsBeR8.png) |
| The glass option (Windows' blur, any color) | ![The glass option](https://i.imgur.com/fbAnalU.png) |
| Following Windows' mode (black in dark mode) | ![Auto](https://i.imgur.com/wNJKUiA.png) |
| The other way around (light in dark mode) | ![Auto inverted](https://i.imgur.com/tMr0Hqo.png) |
| Your own colors | ![Your own colors](https://i.imgur.com/27jYaq7.png) |
| Neon (called Vice in 3.3), with its pause-menu power menu | ![The island turning from Black to Neon, then its power menu opening as a pause menu](https://i.imgur.com/H6UxMXU.gif) |
| Neon's palettes, with the animated neon | ![The island's neon flowing along its edge while it goes through Sunset, Miami, Synthwave, Toxic and Inferno](https://i.imgur.com/vum7r5X.gif) |

## The island in detail

### On the pill

* **Styles**: a black pill at the top center; the Fixed style, which keeps
  its room so maximized windows stop beside it; a full-width bar like the
  macOS menu bar (or on the left or right side, its items one under the
  other, with rounded inner corners, #6479); or notches like a MacBook's (in the middle, at the corners,
  or three), with rounder or flatter curves, in the Fixed style or in the
  Island style without keeping a strip (each style keeps its own choice,
  #6485). Each item goes in the notch it's dragged to, and an empty notch
  stays small, or can disappear, the bell's too (an option, #6651): it comes
  back when an item or a notification comes to it, and while items are
  dragged between the notches in the settings.
* **Minimized** to a thin line (also at the bottom, or upright on a side), it
  comes back when the mouse reaches it; notches hide together or each on its
  own. It steps aside in full screen and as a screenshot's selection starts.
  Hiding by itself, it can wait for a window instead of the mouse leaving
  (an option, Island style): a line only while a window is maximized or over
  it, back once it's gone. For OLED screens, the line can fade away after a
  while (an option) and come back when the mouse reaches it. It can open
  with a click instead (an option): the line then only grows under the
  mouse. While a timer, Pomodoro or the stopwatch runs, the line is a small
  pill with its ring and time (an option, on at first).
* **Volume**: the wheel changes it, Shift+wheel picks another output device.
  The middle button mutes the volume or the microphone, or switches "Do not
  disturb" on the bell (a moon while it's on); the bell's right click opens
  the notifications with their switches.
* **More items**, each optional (off by default):
  * the processor, memory and video memory use (a click shows graphs);
  * a microphone mute button (it also turns the level to 0 for apps that
    record a muted microphone, back when unmuted);
  * the screen's brightness (the wheel changes it);
  * the keyboard's language and input mode (中 or 英, あ or A, 가 or A, or
    PT...; a click switches keyboards, a bubble shows a change while the
    pill is minimized), and a bubble when Caps Lock is turned on or off;
  * the microphone, camera and location in use (colored icons; the apps'
    names under the mouse);
  * USB drives (on by default: open or eject them, and a notice when one is
    plugged in);
  * the Recycle Bin (how many items; open it, or empty it with a second
    click; always, or only once what's in it weighs 100 MB, 500 MB, 1 GB or
    5 GB, coming and going by itself);
  * a timer, a stopwatch (with hundredths) and Pomodoro, each on its own (all
    three can run at once), like the macOS Clock app: the lengths in hours,
    minutes and seconds on wheels (the mouse wheel, a drag, or typed), a ring
    while it runs, Pomodoro's focus and break chosen too (25 and 5 minutes
    at first); the pill shows the one ending first, a notice when each ends;
    and alarms (a time on wheels, an optional name and the days it rings:
    every day, weekdays, weekends, any days, or once, turning itself off
    after ringing; each on or off, with or without a sound);
  * an audio visualizer (bars pulsing with the beat of the playing app's
    own sound, or any sound, like VLC's, only while something plays, with
    its sensitivity and color: the icons', Windows' accent, a rainbow or
    your own);
  * song lyrics (an option, off by default, goes online: each song's title
    and artist are sent to lrclib.net): the line sung now on the pill, in
    time with the song (placed anywhere in the order, its size, color and
    longest line chosen, the next line coming up as the one before goes; or
    in the song title's place while a line is sung, the title back between
    lines), and all of them in its panel (the line now lit and kept in the
    middle, a line clicked goes there in the song); only for songs (with an
    artist, 45 s to 20 min when the app tells the length, not videos or
    voice messages), and not for the apps turned off under "Apps that look
    for lyrics";
  * AI usage (an option, off by default, never online): how much of Claude
    Code's and Codex's limits is used (and other services', from a JSON
    file on this PC that you choose), the one closer to its end on the pill
    with the time until it starts over (yellow from 70%, red from 90%), and
    both the 5-hour session and the week in its panel. It reads only what
    the agents keep on this PC, never their logins: Codex's own logs, and
    for Claude Code in a terminal (Pro and Max plans) what it gives its
    [status line](https://code.claude.com/docs/en/statusline), saved by a
    line you add to its script (the panel copies it; see Technical notes). The
    Claude desktop app doesn't leave
    its limits on this PC, so its use doesn't show;
  * your commands: shortcuts you add to programs, files, folders, links or
    command lines (a command line runs in its own hidden job; one that
    fails shows a terminal), each with the icon of what it opens; they're
    listed in their panel, and any of them can also be a button on the pill;
  * the network's speed (up and down; a click shows its graphs of the last
    minute, with a button to Task Manager, #6932), Windows' additional
    clocks (other cities' times, shown as soon as they're added in Windows; a click opens
    Windows' list of them) and the time until the next event, alarm, timer
    or Pomodoro part (each can be left out; in the next 12 hours; a click
    opens it);
  * the pill filling like a loading bar (each an option, off by default, in
    the Animations tab): with the progress apps show on their taskbar button
    (downloads, copies, installs), and with the battery's charge while a
    laptop charges; one bar across the notches (the whole bar in the Bar
    style), with a solid line under it like the taskbar's; a color for each
    kind (downloads and other apps, Windows' file copies, the battery): green,
    blue, Windows' accent or your own (red for an error, yellow paused); it
    moves simply, as a liquid wave with bubbles or as a glow with particles;
    paused it breathes, an error shakes, done flashes with a check, canceled
    drains back; a browser's download standing still for 30 s shows paused
    (browsers never tell the taskbar);
  * a ring along the edge with the battery's charge (an option, off by
    default, in the Animations tab, #6071): on the battery's notch or the
    pill, or on every notch; green above 40%, yellow down to 20%, red below;
    not as the line, nor on the Bar style;
  * the virtual desktops (a dot each; the wheel switches, a click lists them
    with a new one and an "x" to close);
  * the app in focus on that monitor (with its window's title too, if
    chosen), light and dark mode, the profiles and a power button;
  * notes (with topics), tasks (the last ten done kept), and keyboard
    shortcuts to remember (recorded, or imported from komorebi's whkdrc);
  * the weather, updates, folders and places, wallpapers and komorebi (see
    the panels below);
  * the control center's buttons (night light, the hotspot and airplane mode
    switch right there; Wi-Fi, Bluetooth, projecting and accessibility open
    their list under them; the others are shortcuts). The other way around
    too: every pill item that opens something (the calendar, notifications,
    what's playing, the power button, folders, the timer...) can be a
    control center button, added with Edit.
* Every icon shows its name under the mouse (the tips can be turned off), and
  the item under the mouse gets a gray highlight (can be turned off too).
* **Faísca** (off by default, her own tab): a little light that lives on the
  pill as an item of its own, in every style, and on the minimized line too.
  Her eyes follow the mouse; she dances with the music of the apps you
  check, reacts to what the PC does (each reaction with its own switch),
  gets hot when the processor, memory or graphics card work hard and sleeps
  while you're away. A click opens her panel: why she is as she is and what
  she reacted to lately, optional care (food, water, energy and love; she
  never goes away) and five small games with your records kept on this PC.
  Her sounds stay off until you turn them on. While she moves, the island is
  drawn again up to 30 times a second; on a slower PC, turning off her dance
  and her eyes following the mouse makes it lighter.

### Notifications

* **Apps with unread notifications** show on the pill with their count (from
  Windows' notification center or the taskbar button, also with the taskbar
  hidden), and the bell gets a red dot until the list is opened; the Widgets
  button's news too. Ones that came while the island wasn't running show as
  it starts.
* A click opens the app at its latest notification (an app hidden in the
  tray, through its tray icon); one with nothing to open shows the list.
  Opening the app in any way, or the app clearing them in Windows, clears
  them on the island. Apps that send under several names (Phone Link's phone
  apps) show as one icon (an option, on by default).
* **New ones drop out of the pill** for a few seconds (not with "Do not
  disturb"), with the sender's picture when there's one. Messages can be
  answered right there in apps that offer it (Shift+Enter for a new line);
  a long one shows on up to three lines under the mouse; its "x" deletes
  it, its arrow ignores the app for a minute. With the bar style, it drops
  from the bar's middle. They can also come at a point of the screen you
  choose instead (one of nine: the corners, the edges' middles or the
  center), sliding in from its edge; their size (50% to 200%), width and
  corners are settings too. A long text can stay on one line and scroll
  under the mouse (an option, #6200).
* **The list** (the bell): up to half of the screen, scrolling smoothly;
  clear one or all (Windows' center too); its gear has "Do not disturb",
  the banners in the pill and showing what they say. In "Do not disturb",
  calls, alarms and reminders still ring, or stay silent too (an option).
* Chat apps that only blink their tray icon (the Chinese WeChat, WeCom,
  DingTalk) show on the pill with their dot when it starts blinking.
* Status notices from the pill (an option): the charger plugged in, the
  battery under 20% and 10%, a Bluetooth audio device connected, "Do not
  disturb" turned on or off.
* Optional: what's copied in a bubble under the pill (not password
  managers', nothing kept); Win+N and Win+A opening the island's
  notifications and control center, Win+J (or keys you record in the
  settings) minimizing it to its line and back (the Bar style hides
  altogether); the Snipping Tool's
  notification
  showing the screenshot in Explorer.

### Panels

Each one grows out from behind the pill, under the item clicked, with a
little bounce.

* **Control center** (its own icon), like on macOS: Wi-Fi (the networks,
  connecting with a password, Windows' reason when it fails, forgetting one;
  the cable's state and speed), Bluetooth (the paired devices; a click
  connects headphones and speakers), "Do not disturb", night light, project,
  cast, live captions, accessibility (the magnifier, the narrator and the
  on-screen keyboard started from a button, color filters, sticky keys),
  brightness (a laptop's screen and monitors with DDC/CI, a slider each; on
  an HDR monitor, Windows' brightness of SDR content, set with an
  undocumented Windows call, the one Twinkle Tray uses, that is checked and
  given up on if it fails; DDC/CI can be turned
  off for monitors or docks that flicker), the volume, the output device and each app's volume (with its
  percentage), the battery, the mobile hotspot (its name and password
  changed right there) and airplane mode. A page
  opened alone from its icon on the pill has an arrow back to the whole
  control center. "Edit" chooses and orders
  its controls like on the iPhone, with shortcuts (dark mode, screenshot,
  lock, emoji, the clipboard, Task Manager, Calculator, File Explorer, show
  desktop, the on-screen keyboard, the touch keyboard, Windows Settings, the
  Win+X menu).
* **Sound**, **battery** (with the power plan and modes) and **brightness**:
  only that, like on macOS.
* **Calendar** (the clock): your events, with reminders in the pill; the
  holidays of Windows' country (optional); .ics agendas (a link, like Google
  Calendar's secret iCal address, or a file), read only, each in its color,
  with the next events under the month; today's color; your past events
  hidden after a day, a week or 30 days, their count (up to 200) and
  deleting them. Or as a card (an option): the chosen day big beside the
  month, buttons for an alarm, a timer and your agendas, that day's events,
  and the upcoming events and holidays. An event's reminder says what it
  does in the editor.
* **What's playing** (the note): the cover, the song, a timeline,
  previous/play/next, the output's volume and a mixer for every app with an
  audio session there (including apps without media controls). Click an app's
  icon to mute it. The player also keeps the playing app's own volume;
  the device volume and Windows mixer button sit below it. The mixer's
  arrow expands its app list, collapsed each time the panel opens.
  The buttons and the cover with the title can sit on the pill (its width chosen, scrolling
  while it plays if chosen); with several apps playing, chips with their
  icons pick one ("Automatic" follows Windows), Shift+wheel on the pill too.
  A click on the cover brings the app to the front, and the whole title and
  the artist show under the mouse. The song and source chips need Windows
  media controls; apps without them (like VLC 3) still appear in the mixer.
* **Folders and places**: folders you pin and Windows' places (This PC, the
  Recycle Bin, Settings pages...), browsed in columns like the Finder; a
  search (a name or *.pdf), sorted as in Explorer (by name, date modified,
  type or size, either way, the date, type or size shown), only one kind of
  file shown (pictures, videos, documents...) or folders mixed with the
  files, "Open in Explorer"; files dragged out (copied or moved, asked once)
  or onto a folder, a file or its path copied from its row; Windows' places
  opened with a click (their pin pins them); each pin with its own icon and
  color (on the island only); files starred as favorites, with the pins
  (copy the file or its path from there; one moved or deleted leaves the
  list, one on a drive taken out comes back with it). Pictures, videos and
  documents show thumbnails, and a bigger preview when the mouse rests on
  one (an option, on by default).
* **The shelf** (an option): files dropped anywhere on the pill (but on
  the folders' item) wait there, the newest first, 5 to 30 of them (10 by
  default, the oldest going); its item shows how many, and its panel
  their thumbnails, to drag them into another app (copied or moved as
  chosen for the folders panel), open them or take them off. Only their
  places are kept, not copies.
* **Wallpapers** from a folder you pick: thumbnails, a transition (fade,
  circle, slide or zoom), on that monitor; the wheel on the item goes to the
  next one.
* **komorebi** (if installed): start, stop and reload (with whkd and masir if
  chosen; a terminal shows what failed; nothing is installed for you, and the
  mod never ends komorebi by itself), and its layout on the pill after a
  dot per workspace, whose menu has the layouts (columns, rows, grid, BSP,
  the stacks, scrolling), tiling, monocle and pause, like yasb's.
* **Weather** (now, the next hours and the week, for a city you type, or
  your location with "Use my location", asked by Windows' own permission; in
  °C or °F, or as Windows' measurement system says; its details as cards,
  like a phone's, if chosen) and **updates** (apps with a newer version in winget, updated in a terminal:
  one, the ones ticked or all, an app can be ignored; and Windows updates
  waiting; checked every 1 to 24 hours).
* **Power**: sleep, restart, shut down (these two ask first), lock and sign
  out, like the macOS Apple menu.

### Tray icons

* The other apps' tray icons: the pinned ones on the pill, the others opening
  sideways from "⋯", or in a list under the pill (a grid like Windows', or
  with their names). Clicks work like on the taskbar, and their names show
  under them.
* Pin one with a middle click, or the pin that shows after two seconds;
  drag them to reorder, anywhere on the pill (every style and notch), or
  between the list and the pill. Each island (or its profile) keeps its own.
* A long list shows twelve at a time (an option) and scrolls with the wheel.

### Look, place and monitors

* **Colors**: black, graphite, light, Windows' accent color, glass, black or
  light following Windows' mode (or the other way around), your own (fill,
  texts, icons; a warning when they're hard to read), or the colors of the
  app in front; the opacity; **glass** (Windows' blur on the island in every
  style and on the panels; with Windows' transparency effects on, a plain
  color otherwise or with the energy saver), translucent (a lighter tint
  and livelier colors) or not, and blurred more than Windows' own if you
  like; and frosted glass on the bar and the Fixed style's strip. The bar
  can also be see-through: only its items, or only the blur with the frosted
  glass (#6109).
* **Sizes**: the island, its icons and its texts (each on its own: smaller
  icons with the clock and percentages as they are), the pill's height,
  corners and the room at its ends, and the panels (100% to 150%).
* **Icons** (a tab of their own): every icon the island draws, about 200
  in groups, each shown as it is now; a click gives one a picture of your
  own (PNG, SVG, ICO, JPG...), its brush a color of its own, its "x" gives
  the pack's back. The pack, from a list: Windows' (Windows 11's), Windows
  10's, emoji (Segoe UI Emoji, in the island's colors or their own), nine
  free online packs downloaded once when chosen (**Fluent** by Microsoft,
  **Ionicons** like the iPhone's, **Lucide**, **Tabler**, **Phosphor**,
  **Material** by Google, **Bootstrap**, **Iconoir** and **Heroicons**; the
  row fills as one downloads, and a downloaded one's bin deletes it), or
  your folder: a picture per icon named after it, like `wifi.png` or
  `battery-5.svg` (or by its
  code in Segoe Fluent Icons, like `E713.png`); **Save Windows' icons**
  puts every icon in it, named, to change the ones you want, and a change
  shows a moment later. An icon a pack hasn't stays Windows'. Per profile,
  so each monitor can have its own.
* **Place**: anywhere on the screen (or drag the pill, which snaps to the
  edges and corners); a place, icons and a clock of their own for some apps
  (the pill style); on the lower half its panels open upwards, and upright
  on the left and right edges.
* **Monitors**: the main one, another one, the one with the mouse, or all of
  them (each with the main island's settings or a profile of its own);
  moving to another monitor, it glides there.
* **Profiles** (up to 10; a pill button switches them; each can turn on by
  itself with an app in front or a style chosen, #6166), **backup** (export
  and import, and Reset to put the settings back as they came), and the
  **language** (English, Portuguese, Chinese Simplified and Traditional,
  German, Spanish, Russian, Japanese, Vietnamese, French, Turkish, Korean,
  Indonesian, Polish, Thai, or Windows'; Windhawk's settings too).
* **Animations**: springs everywhere; for slower computers, only the
  essential ones or none, their speed, and about 90, 60 or 30 frames a
  second.

### The island's settings

Right-click the island and click the gear under it (with the bar, the right
click opens them), or the gear in the control center. They open in a window
of their own, like Windows' Settings (resizable, in the island's colors,
over Mica on Windows 11): a side bar with the search and a tab for each
subject (General, Place, Look, Icons, Animations, Pill, System, Desktop,
Apps and tools, Tray icons, What's playing, Clock and calendar, Notifications,
Monitors with two screens or more, then Dock, About and Logs), and each
option on a card with a line saying what it does. The island's preview
stays at the top of the tabs that change it: its items in their order,
dragged to move them. A dimmed option says why under its name; a click on
that line shows everything it needs, and "Yes, change" turns it all on at
once ("Restore what changed" puts it back). Logs copies or saves (to a
file you pick) a summary of the PC, the island's settings and its last
300 log lines, without turning on Windhawk's logs. Windhawk's settings turn
the island on and set up the taskbar, the dock and its animations.

| Section | What it sets |
| :--- | :--- |
| Profiles | Up to 10 sets of the island's settings: "+" saves the current ones, a click applies one, the one in use keeps every change; a pill button switches them (Shift+wheel); a profile's pencil makes it turn on by itself with some apps in front or with a style chosen (and, after its app, go back to the one before or stay). Notifications, notes and tasks aren't in them. |
| Backup | Export or import a file with notes, tasks, shortcuts, your commands, events, the agendas' links (keep it private), pinned folders, the wallpapers' folder, profiles and settings. They're kept by Windhawk on this computer, for every account on it. Reset (a double click) puts the island's settings back as they came; notes, tasks, events and profiles stay. |
| Language | English, Portuguese, Chinese (Simplified and Traditional), German, Spanish, Russian, Japanese, Vietnamese, French, Turkish, Korean, Indonesian, Polish, Thai, or Windows' display language; the dates follow it. The list shows the GitHub name of whoever translated a language, for the ones people translated (see Credits). |
| Style | Island, Fixed or Bar, and what only that style has: the notches (none, middle, corners or three, for each style; their curves; hiding each on its own; hiding an empty one; which notch's line opens the island), dragging the pill, upright on the sides. |
| Place | Where it sits (per monitor), a place and icons per app (pill style), the distance from the edges. |
| Hiding | Hiding as a line after a time, or only while a window is maximized or over it, or as only the clock (also the Bar hidden with Win+J); a timer going on the line; the line's opacity, fading away after a while for OLED screens, opening it with the mouse or a click, and how long the area that brings it back is; the minimize arrow; Win+J (its keys recorded by a click). |
| Look | The colors (your own with Windows' color dialog), the opacity, glass (translucent, its blur, light and shadow like macOS 27) and frosted glass, a see-through bar, colors following the app in front, the size, the icons' size, the texts' size, the pill's height, corners and the room at its ends, the edge around the island, its panels and bubbles (0% for none), the panels' size, panels as wide as the island; the Bar style's side (top, left or right) and inner corners, drawn, and its items at the screen's corners; the hover highlight and the tips. |
| Icons | The pack (a list: Windows, Windows 10, emoji, nine online ones or your folder), the emojis' and your pictures' colors, your folder (choose it, open it, save Windows' icons into it), and every icon in groups, each with a picture or a color of its own if you like. |
| Animations | On or off, all, partial or none, the speed and the frames a second (the dock's are in Windhawk's settings); the pill filling and the battery's ring. |
| System | Its items (see above), and the pill as a loading bar: downloads (a browser's still one shown paused), file copies and the battery charging, their colors and how it moves. |
| Control center | Its buttons on the pill: night light, Wi-Fi, Bluetooth, hotspot, airplane mode, project, cast, captions, accessibility, screenshot, lock, emoji, clipboard, Task Manager, Calculator, File Explorer, show desktop, the on-screen keyboard, the touch keyboard, Windows Settings, the Win+X menu and komorebi, each in its own place; komorebi's layout; external monitors' brightness over DDC/CI. |
| Tray icons and media | Where the icons not pinned open (sideways, a grid or a list with names), how many show and the grid's columns; what's playing's note, buttons, cover and title on the pill, the wheel changing the song, the title's width and scrolling. |
| Clock | The time (off: only the date), kept in the middle with the other items around it, 24 or 12 hours (a small AM/PM), seconds, the day of the week, the date and its order, the year, the month as a number, the holidays, world clocks, the time until the next event. The date follows Windows' regional format, in the island's language when one is chosen. |
| Notifications | "The island handles notifications and their sounds" (see Good to know), calls, alarms and reminders silent in "Do not disturb", Win+N and Win+A, the apps' icons on the pill and one icon per app, the apps folded into an arrow, what's copied, and the Snipping Tool's screenshots in Explorer. |
| Banners | Banners in the pill (also minimized) or at one of nine points of the screen (picked on a little screen), their size, width and corners (drawn), long texts scrolling under the mouse, hiding Windows' banners, pictures from the web, the Caps Lock notice and the status notices. |
| Monitors (2+ screens) | One monitor, all of them or the one with the mouse, on a map of the real layout; the main island (tray, sounds and Windows' banners); which islands show the notifications (the main one by default; calls, alarms and reminders always on it); each other screen "Same as the main one" or a profile; notification options are the main island's. |

## The dock in detail

The "Taskbar" setting (the Windows taskbar stays as it is by default) turns
the Windows taskbar into a dock like the one on macOS; or keeps the Windows
taskbar, transparent with only its apps (a soft shadow, the magnification and
the bounces; it only takes clicks around its apps), or as it is (all of it,
or only its apps).

![The transparent taskbar, with only its apps](https://i.imgur.com/z0FMhlK.gif)

* **Compact and floating**: the app icons on a rounded shelf a little above
  the bottom edge; the icons' size, the space between them, the gap at the
  bottom, the corners and the background (a see-through tint with a thin
  edge, or none) are settings.
* **Magnification**: the icons grow in a wave that follows the mouse and
  pushes their neighbors aside (a click always goes to the icon under the
  mouse), sharp from the apps' own bigger pictures; the dock makes room above
  itself, and the windows' previews open right above it.
* **Bounces**: an app's icon bounces while it opens and when it needs
  attention; after a click, the dock waits for the app before hiding.
* **Attention while hidden**: only the app's icon peeks out from the bottom
  edge and bounces (or the whole dock, or nothing).
* **A line between the pinned apps and the open ones** (optional, 3.1): a
  thin line like the macOS dock's, which follows the icons as they grow.
* Apps grow in and the others slide over; dots under the open apps.
* **Hidden until you need it** (optional): it shows when the mouse reaches
  the bottom edge (or a height over it you choose, the same on every
  monitor), not over full-screen games and videos. "When it hides" can keep
  it up on the desktop and hide it only while a window is maximized, or is
  over it, like the island (#6202, #6368).
* **A width of its own** (optional, #6152): the dock stops at a width you
  choose, and the other apps scroll with the mouse wheel, like a box.
* The magnification, the bounces and "When it hides" work on the Windows
  taskbar kept as it is with only its apps too (an option there, #6167).
* Without the island, the clock and the tray stay at the dock's right end, in
  their own pill (unless hidden in the settings).

## Compatibility

Please read this before opening an issue: problems on anything marked **not
supported** are closed without a fix.

| Status | What |
| :--- | :--- |
| **Supported** | Windows 11, 64-bit (x64 or ARM64), kept up to date by Windows Update, with a current Windhawk |
| **Not supported** | Windows 10 (Microsoft ended its support on October 14, 2025), 32-bit Windows, Windows 11 versions no longer updated by Microsoft, Insider builds |
| **Not supported together** | Taskbar replacements (StartAllBack, ExplorerPatcher and the like), other dock mods, and mods that restyle the taskbar or its auto-hide while the dock is on (see "With other taskbar mods" below) |

On Windows 10 or 32-bit Windows it may still start, but nothing there is
tested or fixed.

## Good to know

* The dock needs the taskbar at the bottom: on another edge, the taskbar
  stays as Windows has it, and the island stays clear of it.
* Windows' newer taskbar on some Insider builds has none of the parts the
  dock styles (#6888): the taskbar stays as Windows has it there.
* The Win+X button presses those keys for you, and Windows drops them while
  an app run as administrator is in front, unless Windhawk runs as
  administrator too.
* **With other taskbar mods**, choose "Windows taskbar, unchanged"
  (optionally without its clock and tray) or "only the apps". Don't combine
  the dock with mods that restyle the taskbar or its auto-hide (Windows 11
  Taskbar Styler themes, Taskbar Auto-Hide Instant Show) or other dock mods;
  for a transparent taskbar, use this mod's own option.
* **Auto-hide**: hiding the taskbar turns on Windows' auto-hide while the mod
  is on, and back off afterwards (also after a crash). If Explorer isn't
  running when the mod is turned off, turn it off in Windows' settings.
* **Windows' settings**: the control center changes them itself, like
  Windows' quick settings (dark mode, night light, the power plan and mode,
  the microphone's mute, the output device, Wi-Fi networks, accessibility,
  the display mode, brightness, the radios), and a virtual desktop's name
  given with the pencil in the desktops list; they stay as set.
* **"The island handles notifications and their sounds"** (off by default):
  Windows' "Do not disturb" stays on while the island runs ("alarms only"
  while the island's own is on), so Windows stays quiet and the island shows
  each notification and plays its sound as it comes; calls, alarms and
  reminders show in the pill with their buttons and ring until closed. It's
  turned back off when the island stops or the mod is turned off (also after
  a crash or a shutdown), and left off if turned off from Windows.
* **Windows' banners**: while the island shows a notification, Windows'
  banner is moved off the screen (an option); calls, alarms and reminders
  keep it, and nothing changes in full screen.
* **Over full-screen apps** (off by default): the island is put back on top
  of borderless full-screen apps when one comes to the front. Games in
  exclusive full screen still draw over it. A window over a game can cost a
  little performance, and some games' anti-cheat may not like windows over
  them: turn it on only where you need it.
* **Online only when turned on** (all off by default): pictures from the web
  in notifications (over https, only for apps allowed online), the weather
  ([Open-Meteo](https://open-meteo.com), every 30 minutes while shown; with
  "Use my location", Windows' location rounded to about a kilometer goes
  there instead of a city), the
  holidays ([Nager.Date](https://date.nager.at), once a year), song lyrics
  ([LRCLIB](https://lrclib.net), once a song: its title and artist, only
  for songs), the agendas'
  links (at most every 15 minutes), updates (winget, every few hours;
  Windows updates are read offline) and the online icon packs (once,
  when one is chosen: about 150 small SVG files from
  [jsDelivr](https://www.jsdelivr.com)'s CDN, a plain request for each,
  kept in the mod's storage), the weather's icons (the same way, about
  a dozen files, when chosen for the weather) and Faísca's Glass sound pack
  (once, when picked for one of her sounds: 25 small WAV files, about 1.3 MB,
  from the same CDN, at a fixed commit, each one checked against its SHA-256;
  only the files are asked for). Updates run only when asked, in a terminal,
  accepting nothing for you.
* **Storage**: Windhawk keeps the settings, notes and the rest for the whole
  computer (every Windows account sees the same ones; the alarms, the
  timer's lengths, the folders' pins, favorites and order, the shelf's
  files, the lyrics' and the visualizer's apps and your commands are each
  account's own); export a backup before formatting.
* **Two processes**: the island runs in a `windhawk.exe` process of its own,
  so a problem in it can't take the taskbar down; the dock runs in
  `explorer.exe`. If the graphics driver resets, the island starts again by
  itself.
* **Similar mods**: [Dynamic Island for
  Windows](https://windhawk.net/mods/dynamic-island-for-windows) (a pill for
  media, downloads and the clipboard), [Island Media
  Controls](https://windhawk.net/mods/island-media-controls) (media controls
  on the taskbar), [TopBar for Windows](https://windhawk.net/mods/windhawk-topbar)
  (a top bar with flyouts) and [Taskbar Dock
  Animation](https://windhawk.net/mods/taskbar-dock-animation) (magnified
  taskbar icons). This mod brings the island and the dock together, as one
  macOS-like top and bottom.

## Not planned, and why

Some ideas won't be in the mod, at least for now:

| Idea | Why not |
| :--- | :--- |
| The Liquid Glass lens, its edges bending what's behind (#6105, #6111) | Windows' blur can't bend, so it doesn't show in screenshots or recordings; doing it from a screen capture weighs on the GPU and froze the island. |
| The island as the whole taskbar (#6330) | It would need a taskbar of its own (the windows' list, thumbnails, jump lists). |
| Email on the island (#6064, #6166) | It would have to sign in to your mailbox; mail apps already send Windows notifications, and the island shows those. |
| Deleting Windows' notifications one by one (#6159) | It needs the app's package identity; the island only reads Windows' notifications. |
| Drawing over games in exclusive full screen (#6740) | Windows doesn't show other windows over them (borderless full screen works, see Good to know). |
| A Stage Manager like macOS' (#6071, #6166) | It would move and shrink every app's window all the time. |
| A widgets panel like macOS' (#6166) | A second app inside the island; its items and panels already cover most widgets. |
| Drawing with DirectComposition (#6166) | A rewrite of how the whole island is drawn. |
| AI agents that need an API key or a cookie (#6636) | The mod doesn't read other apps' logins or tokens. |
| The Bar at the bottom, around the dock (#6655) | The dock's width changes all the time, so the two would fight for the same space. |
| Blur on the empty parts between the notches (#6795) | Windows' blur works on whole windows; it would take another window following every notch. |
| Arabic (#6809) | Besides the texts, the whole island would have to be mirrored right to left. |
| Players that don't use Windows' media controls, like PotPlayer (#6835) | Reading them another way is code for one player that breaks with its updates. |
| New dock features (#6065, #6202, #6794) | The dock is Windows' own taskbar changed from the inside, the part that breaks most with Windows' updates, so it stays as it is (fixes only). Mods made only for a dock (MacOS Style Dock, DynamicDock, Taskbar Dock Animation, Windows 11 Taskbar Styler) work with the island: in the mod's settings, choose "Windows taskbar, unchanged (to use other taskbar mods)". |

## Contact

I'm **caliberda**, a developer from Brazil, and I keep working on this mod:
new versions bring bug fixes only (see the top of this page). Write in
English, Portuguese or your own language.

* **Bugs: only an issue on GitHub**: [report a
  bug](https://github.com/ramensoftware/windhawk-mods/issues/new?labels=mod-bug&title=%5BMac%20Island%20%26%20Dock%5D%20&body=Mod%20author%3A%20%40cesarkali%0A%0A).
  It mentions me (@cesarkali), so I see it, and GitHub tells you when the
  version with the fix comes out. Bugs sent anywhere else can't be followed
  there.
* **Instagram [@cesar.kali](https://www.instagram.com/cesar.kali)**: to follow
  my projects.
* **[island.caliberda.com.br](https://island.caliberda.com.br)**: the mod's
  site, every option explained step by step, the roadmap and your votes.
* **[caliberda.com.br](https://caliberda.com.br)**: my site, with my other
  projects.

## Credits

* The code that reaches the taskbar's XAML is based on
  [**Taskbar tray auto-hide (show on hover)** by m417z](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/taskbar-tray-show-on-hover.wh.cpp)
  (GPL-3.0).
* If you reuse this mod's code, or it inspired your work, please credit
  [**Mac Island & Dock by caliberda**](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/mac-island-dock.wh.cpp)
  with that link (and m417z's mod above, for the taskbar XAML code). This is
  a request, not a license condition.
* Inspired by the **macOS** menu bar, Control Center and Dock, and the
  iPhone's **Dynamic Island** (Apple).
* **Thiago Silva**: the Liquid Glass's light and shadow like macOS 27, its
  thin sliders and the white circle on the buttons that are on.
* **caotu2k5**: the review of the Vietnamese texts.
* **11ethann11**: the first French texts (#7063).
* **cslavioindo**: the Indonesian texts (#7560).
* **salackij-bit**: the Polish texts (#7632).
* **notactuallyoak**: the Thai texts (#7655).
* **Parkerlu26**: the Traditional Chinese texts (#7698).
* **Pedro** ([pedrospeckv](https://github.com/pedrospeckv)): the code for AI
  usage to show other services from a JSON file (#7307).
* The Neon theme (Vice in 3.3): inspired by the neon desktop setup that
  [**Unknown Tech**](https://www.youtube.com/watch?v=A2qGRvOqDeo) made with
  [**YASB**](https://github.com/amnweb/yasb)'s top bar and pause menu.
* The online icon packs, downloaded when chosen (not part of this mod):
  [**Fluent UI System Icons**](https://github.com/microsoft/fluentui-system-icons)
  by Microsoft (MIT), [**Ionicons**](https://ionic.io/ionicons) by Ionic
  (MIT), [**Lucide**](https://lucide.dev) (ISC),
  [**Tabler Icons**](https://tabler.io/icons) (MIT),
  [**Phosphor**](https://phosphoricons.com) (MIT),
  [**Material Symbols**](https://fonts.google.com/icons) by Google
  (Apache 2.0), [**Bootstrap Icons**](https://icons.getbootstrap.com)
  (MIT), [**Iconoir**](https://iconoir.com) (MIT) and
  [**Heroicons**](https://heroicons.com) by Tailwind Labs (MIT).
* The weather's icon sets, downloaded when chosen (not part of this mod):
  [**Meteocons**](https://github.com/basmilius/weather-icons) by Bas Milius
  (MIT) and [**Weather Icons**](https://github.com/erikflowers/weather-icons)
  by Erik Flowers (SIL OFL 1.1).

## Technical notes

How some features work (Windows has no public API for them; a feature is
left out if Windows doesn't match):

* notifications: read only from Windows' notification database, cleared
  with Windows' notification history interface, replies through the app's
  own handler; a call's or alarm's banner read with UI Automation;
* night light: its state in the registry (CloudStore); the output device
  and airplane mode: Windows' own interfaces; cast, captions, the narrator
  and color filters: Windows' shortcuts; "Do not disturb": the notification
  center's interface;
* the glass: Windows' own blur behind a window;
* Faísca: drawn with the island, at most 30 frames a second and only while
  she moves; her reactions come from what the island already watches (the
  copy and download progress Explorer reports, the clipboard's listener for
  screenshots, the volume, USB and power notifications, the network, the
  media session's song); her sounds are made in memory and played with
  waveOut on a thread of their own, a file of yours read with Media
  Foundation only when it's chosen; the apps she dances to, her care and her
  games' records are kept in the mod's storage;
* apps using the microphone, camera and location: Windows' audio sessions,
  Media Foundation's sensor monitor, and the record in
  CapabilityAccessManager (newer builds may not keep it up to date);
* USB drives: ejected like "Safely Remove Hardware";
* the Recycle Bin: watched with SHChangeNotifyRegister, counted with
  SHQueryRecycleBin and emptied with SHEmptyRecycleBin (on threads);
* the network's speed: the adapters' counters (GetIfTable2), read once a
  second only while it shows; the visualizer: the playing app's audio
  session's peak meter (or the output's, IAudioMeterInformation), 30 times
  a second only while something plays (the output's peak once a second
  while it's on, to know some sound plays);
* song lyrics: LRCLIB's API (lrclib.net/api/get, then /api/search, then
  /api/search again with the bare title and the first artist; results are
  taken only when their title, artist and length match) by the title,
  artist and length Windows' media controls give, only for a song (not a
  video, as the app says: its playback type), on a thread, the last few
  songs kept in memory;
* hiding only for a window in the way, and only the clock when hidden
  (the island, the dock and the transparent taskbar): Windows' events
  about the apps' windows (SetWinEventHook: made, shown, moved, cloaked,
  brought to the front; in explorer.exe on a thread of its own), the
  windows looked at again only after one, no polling;
* AI usage: read only while it shows, when Windows says its files
  changed (FindFirstChangeNotification, read on that thread, no
  polling), from files on this PC, nothing sent anywhere. Codex: the
  "rate_limits" it writes in its sessions' logs
  (`%USERPROFILE%\.codex\sessions`, or under `CODEX_HOME`). Claude
  Code: the `rate_limits` of the JSON it gives its status line's command,
  saved in `claude-status_<your account's SID>.json` in the mod's storage
  folder, made first so only your account can read it. The island never
  changes Claude Code's settings: the panel's "Copy the line" copies the
  line to add to your status line's script (with the file's path). With
  Git Bash, which Claude Code runs its status line in when it's
  installed, it's `printf '%s' "$input" > '<that file>'`, for a script
  that read its input with `input=$(cat)`; without it,
  `$stdin | Set-Content -Encoding utf8 -LiteralPath '<that file>'`, for a
  PowerShell script that read it with
  `$stdin = [Console]::In.ReadToEnd()` (add it after that line). Without
  a status line yet, the command `cat > '<that file>'` (Git Bash) only
  saves it and shows nothing. Custom (JSON file): a `.json` file on a
  drive of this PC (never a network path, up to 256 KB) that you choose
  and that another tool of yours keeps up to date; the island only reads
  it. One service is `{"name": "...", "windows": [{"label": "5h",
  "used_percentage": 42, "resets_at": 1767225600}]}` (`used` works too,
  `resets_at` in seconds or milliseconds), with an optional `"pill_name"`
  (a shorter name for the pill), `"updated_at"` and `"icon"` (a picture,
  `.ico` or `.exe` on this PC, or an app's AppUserModelID). Several go in
  a JSON array or in `{"providers": [...]}` (up to 8, with 6 limits each).
  "+ Add provider" in the panel keeps more files, each with its own name,
  short name and icon;
* world clocks: Windows' additional clocks (read from the registry,
  watched for changes);
* the pill filling with downloads: the progress apps give their taskbar
  button (ITaskbarList3), read from the bar the taskbar draws under the
  button (its value and its look: normal, paused, error), two hooks in
  Taskbar.dll saying when to look again; posted to the island;
* thumbnails: IShellItemImageFactory (thumbnails only, no icons) on a
  thread, a few hundred kept;
* the shelf: the paths of files dropped on the pill (CF_HDROP), kept in
  the mod's storage; dragged out with SHDoDragDrop;
* commands made by dropping: the paths of what's dropped (CF_HDROP) or a
  browser's link (only http and https), kept in your commands, nothing
  copied;
* panels opening with the mouse: the island's own mouse messages (no
  hook) and a short timer; they open without taking the focus from the
  app in front;
* the fonts: Windows' font dialog (ChooseFont), only the family's name
  kept; clicks through the pill: its windows made transparent to the
  mouse (WS_EX_TRANSPARENT) while the shortcut is on;
* hibernation: SetSuspendState, offered only when Windows allows it; the
  touch keyboard: Windows' own toggle (ITipInvocation), or TabTip.exe;
* virtual desktops: read from the registry (watched), switched with
  Ctrl+Win+Left or Right; renamed (Windows 11 24H2 and later) through the
  shell's IVirtualDesktopManagerInternal, which Windows doesn't document,
  on a thread, the pencil hidden when it isn't there;
* the apps launcher: the shell's Apps folder (what Start lists), read on a
  thread when its panel opens;
* komorebi's layout: `komorebic subscribe-pipe`;
* the icon packs: Windows' fonts drawn by DirectWrite; pictures read on a
  thread of their own (WIC, Direct2D for SVG), your folder watched for
  changes (no polling), each SVG drawn there once (one that shows
  nothing is left out), nothing read while drawing; the online packs
  (one version each) downloaded on that thread from cdn.jsdelivr.net;
* Win+N, Win+A and Win+J (or the keys recorded): a low-level keyboard
  hook, only while one is on or keys are being recorded;
* the settings' Logs page: the last 300 lines the island logs, kept in
  memory (nothing is written until you save them);
* wallpapers: a transition window, then Windows' IDesktopWallpaper;
* the input mode: asked to the app's input method window;
* tray icons: as the apps send them to the taskbar (asked again when the
  mod starts, and kept while it reloads); with Windhawk run as
  administrator, a click reaches only the apps that aren't;
* power modes: the powrprof.dll functions Windows' Settings uses; the
  GPU: performance counters and the driver's own figures.

## License

Mac Island & Dock is free software, under the
[GNU General Public License v3.0](https://www.gnu.org/licenses/gpl-3.0.html)
(GPL-3.0): you can use, study, change and share it, and whoever shares a
changed version must keep the same license and publish its source code.
Copyright © 2026 caliberda; the taskbar XAML part based on m417z's mod
keeps m417z's copyright, under the same license. The online icon packs
and the weather's icon sets keep their own licenses (above).

---

## Português

Feito no Brasil por **caliberda** · bugs: só por [uma issue no
GitHub](https://github.com/ramensoftware/windhawk-mods/issues/new?labels=mod-bug&title=%5BMac%20Island%20%26%20Dock%5D%20&body=Mod%20author%3A%20%40cesarkali%0A%0A) · Instagram
[@cesar.kali](https://www.instagram.com/cesar.kali) · [caliberda.com.br](https://caliberda.com.br) ·
cada opção explicada: [island.caliberda.com.br](https://island.caliberda.com.br)

**Sem recursos novos depois da 3.4.1:** a ilha já faz o que se propôs a
fazer. Esta versão ainda traz duas opções pequenas que já estavam prontas,
e as próximas trazem só correções de bugs. Relatos de bugs continuam muito
bem-vindos.

O topo do macOS e a Dynamic Island do iPhone no Windows 11: uma ilha no topo
da tela com o relógio, uma central de controle, as suas notificações e o
que está tocando; e, se quiser, uma dock como a do macOS no lugar da barra
de tarefas.

![A ilha no topo da tela abrindo: uma mensagem, os apps, a central de controle, o que está tocando e a Faísca](https://i.imgur.com/stXnZQj.gif)

**Nesta página:** [O que ele faz](#o-que-ele-faz) ·
[Começando](#começando) · [Novidades](#novidades-da-341) ·
[Capturas de tela](#capturas-de-tela) · [Compatibilidade](#compatibilidade) ·
[Bom saber](#bom-saber) · [Contato](#contato) · [English](#mac-island--dock)

### O que ele faz

| | |
| :--- | :---: |
| **A ilha**: sempre no topo, como pílula, entalhes como os do MacBook ou uma barra inteira como a do macOS. Um clique num item abre o painel dele embaixo (seus apps, controles, música, configurações), como uma segunda dock. Minimiza para uma linha fina e volta quando o mouse chega nela. | ![Os estilos](https://i.imgur.com/pCMrBuM.gif) |
| **Notificações**: as novas saem da pílula (dá para responder mensagens ali mesmo), os apps com notificações não lidas aparecem nela com o número, e o sino guarda a lista. | ![Uma notificação na pílula](https://i.imgur.com/e1psOKQ.gif) |
| **Central de controle**: Wi-Fi, Bluetooth, o som de cada app, brilho, "Não incomodar", luz noturna e mais, como no macOS; edite como no iPhone. | ![A central de controle](https://i.imgur.com/a63MaEx.gif) |
| **Tudo o mais na pílula**, cada um opcional: o que está tocando, um calendário com suas agendas, o clima, anotações, tarefas, pastas, papéis de parede, o uso do computador, atualizações, áreas de trabalho virtuais, o idioma do teclado, indicadores de privacidade, komorebi... | ![Alguns painéis](https://i.imgur.com/Q7a2g94.png) |
| **Faísca** (opcional, na aba dela): uma luzinha que mora na pílula. Os olhos dela seguem o mouse, ela reage a notificações, downloads e músicas, dança com a música e tem um painel próprio com jogos. | ![A Faísca reagindo na pílula](https://i.imgur.com/6GRrarE.gif) |
| **A dock** (opcional): uma dock como a do macOS no lugar da barra, ou a barra do Windows transparente só com os apps. | ![A dock](https://i.imgur.com/bKiXvzS.gif) |
| **Do seu jeito**: cores (as suas, ou as do app da frente), vidro, tamanhos, posição e ícones por app, perfis, uma ilha em cada monitor. | ![Cores](https://i.imgur.com/GJdJDI8.png) |

### Começando

1. Instale: a ilha aparece no topo da tela.
2. Clique com o botão direito na ilha e na engrenagem embaixo dela: todas as
   opções dela estão lá.
3. **Organize a pílula**: nas configurações, arraste os ícones na prévia da
   ilha, no topo das abas, para mudar a ordem deles na pílula (com
   entalhes, arraste um para outro entalhe). A ilha muda enquanto você
   arrasta. Na própria ilha, segure Ctrl e arraste um item.
4. A aba "Settings" desta página escolhe a barra de tarefas: a dock (só no
   Windows 11), a transparente ou a do próprio Windows.

Os detalhes de cada opção estão em inglês acima e, passo a passo, no site
[island.caliberda.com.br](https://island.caliberda.com.br).

### Novidades da 3.4.1

Um mod mais leve, com correções e duas opções novas: depois de uma revisão
completa do código, o mod tem umas 7.300 linhas a menos que a 3.4.

* **Mais leve para instalar e atualizar**: o Windhawk precisa de uns 60 MB
  a menos de memória para compilar o mod.
* **O calendário** mostra todos os seus eventos do dia, com a lista
  rolando (antes eram 4).
* **Limites de IA na pílula**: escolha quais limites do Claude Code e do
  Codex a pílula mostra (o mais perto do limite, a sessão de 5 horas, a
  semana ou os dois, lado a lado) e o que cada um mostra (o uso, o tempo
  restante ou os dois); aba Apps e ferramentas, abaixo de Uso de IA.
* **A Faísca na ilha escondida**: um controle afasta ela da borda da tela,
  para ela e o brilho caberem na tela (seção Faísca).
* **Novidades** fica com esta versão e a anterior; cada versão mais antiga
  é um botão que abre as notas dela no site do mod.
* **O clique do meio no sino** liga ou desliga o Não incomodar em todas as
  ilhas de uma vez.
* **Corrigido**: pequenos problemas em alarmes, letras de música, clima,
  atualizações, agendas online, notas e pastas com dois monitores, backups
  e a dock, achados na revisão.
* **Corrigido**: a ilha não trava mais quando uma pasta de rede para de
  responder ou quando você copia algo muito grande (como muitas células no
  Excel).
* **Corrigido**: na dock, desligar os pontos sob os apps abertos volta a
  funcionar (a barra transparente fica sem eles).
* **Corrigido**: um emoji nas caixas de texto da ilha é apagado e
  percorrido como um caractere só.
* **Corrigido**: O que está tocando mostra o ícone e o controle de volume
  de apps que dão ao Windows um ID próprio, como o Eclipse e o Telegram
  (#7959).
* **Corrigido**: o número de um app na ilha não conta mais as notificações
  que você já limpou ou dispensou na ilha (#7910).
* **Corrigido**: o Explorer não fecha mais quando você troca de área de
  trabalho virtual bem na hora em que a barra de tarefas aparece ou some
  (#8087).
* **Corrigido**: "Barra do Windows só com os apps" com a ilha desligada
  mantém o relógio e os ícones da bandeja na barra de tarefas (#8052).
* **Corrigido**: clicar no ícone da bandeja de um app na ilha não move mais
  a janela do próprio app para baixo da ilha, e na grade da bandeja o menu
  dele abre para baixo (#8103).
* **Corrigido**: dois ícones da bandeja do mesmo programa, como dois scripts
  do AutoHotkey, não se confundem mais na ilha: cada um abre o próprio menu
  (#8250).
* **Corrigido**: notificações de apps como o Unigram não mostram mais
  a marcação CDATA no texto, e clicar numa de um app que não está no menu
  Iniciar abre a lista da ilha em vez de um erro do Windows.
* **Corrigido**: "Cantos de dentro da barra" fica apagada, com o motivo e
  um botão para mudar, quando o Liquid Glass ou a barra sempre transparente
  está ligado, já que nenhum dos dois mostra os cantos.
* **Corrigido**: a bolha de uma escolha apagada diz o nome da opção ("Para
  usar “Cantos de dentro da barra”, mude:") em vez de "isto".
* **Na barra de tarefas nova do Windows**, onde a dock ainda não funciona,
  a ilha avisa uma vez, em vez de a dock simplesmente não aparecer (#7792).

As duas últimas versões ficam nas configurações da ilha (aba Novidades),
com um botão para cada uma mais antiga; a lista de todas as versões, com
todas as correções, fica em
[island.caliberda.com.br](https://island.caliberda.com.br/#novidades).

### Capturas de tela

| O calendário | O que está tocando | Notificações |
| :---: | :---: | :---: |
| ![O calendário](https://i.imgur.com/IU85vJ4.png) | ![O que está tocando](https://i.imgur.com/wzCKwo3.png) | ![Notificações](https://i.imgur.com/nmcC43L.png) |
| **O clima** | **Anotações** | **Tarefas** |
| ![O clima](https://i.imgur.com/5fxH29Y.png) | ![Anotações](https://i.imgur.com/Qj0NbXp.png) | ![Tarefas](https://i.imgur.com/29Jdwf7.png) |
| **Atualizações** | **O uso do processador** | **Energia** |
| ![Atualizações](https://i.imgur.com/sL5ksJc.png) | ![O uso do processador](https://i.imgur.com/Vl5mLv0.png) | ![Energia](https://i.imgur.com/lvMsIua.png) |
| **O painel da Faísca** | **Uso de IA dos seus arquivos** | **Um código para copiar** |
| ![O painel da Faísca: como ela está e por quê, as últimas reações, Carinho e Jogar](https://i.imgur.com/AuztcdJ.png) | ![O uso de IA mostrando serviços lidos de arquivos JSON, cada um com nome e ícone](https://i.imgur.com/I7r2msI.png) | ![Uma notificação com um código e os botões Copy code e Open](https://i.imgur.com/HIKMw4K.png) |

| As configurações da ilha | Atalhos de teclado |
| :---: | :---: |
| ![As configurações da ilha](https://i.imgur.com/EXo5l1R.png) | ![Atalhos de teclado](https://i.imgur.com/q75V4Sm.png) |

A central de controle, a Lixeira e as configurações da ilha, aba por aba:

| A central de controle | A Lixeira |
| :---: | :---: |
| ![A central de controle](https://i.imgur.com/e2VBmC6.png) | ![A Lixeira](https://i.imgur.com/j7dcxSC.png) |

| Estilo | Aparência | Ícones |
| :---: | :---: | :---: |
| ![Estilo](https://i.imgur.com/EXo5l1R.png) | ![Aparência](https://i.imgur.com/rKfIBeT.png) | ![Ícones](https://i.imgur.com/3QcjQiK.png) |
| **Apps e ferramentas** | **Notificações** | **Novidades** |
| ![Apps e ferramentas](https://i.imgur.com/ySV5Stq.png) | ![Notificações](https://i.imgur.com/gbRMYKm.png) | ![Novidades](https://i.imgur.com/4m8yQhn.png) |

Os ícones da bandeja dos outros apps: a lista aberta, e abrindo:

![A lista dos ícones da bandeja aberta](https://i.imgur.com/Xt2pVE9.png)

![A lista dos ícones da bandeja abrindo](https://i.imgur.com/ulHZh2A.gif)

Ou em grade embaixo da pílula:

![Os ícones da bandeja em grade embaixo da pílula](https://i.imgur.com/KbdLN4p.png)

Os estilos: a pílula, o estilo Fixo (a pílula guardando o espaço dela,
para as janelas maximizadas pararem ao lado) e a barra, no topo da tela:

![A pílula](https://i.imgur.com/9eLqY38.png)

![O estilo Fixo](https://i.imgur.com/hndh6lx.png)

![O estilo barra](https://i.imgur.com/EkIJ4Zl.png)

Os entalhes do estilo Fixo: três, três com as curvas em 200%, nos cantos
e um no meio; uma notificação saindo do entalhe com o sino; e os entalhes
se escondendo juntos numa linha:

![Três entalhes](https://i.imgur.com/iJUrPeu.png)

![Três entalhes, curvas em 200%](https://i.imgur.com/YBNVGef.png)

![Entalhes nos cantos](https://i.imgur.com/oglSDoR.png)

![Um entalhe no meio](https://i.imgur.com/NxwTVFC.png)

![Uma notificação saindo do entalhe com o sino](https://i.imgur.com/VaSHYWf.gif)

![Os entalhes se escondendo juntos numa linha](https://i.imgur.com/w5CG2rN.gif)

| Cores | |
| :--- | :---: |
| Preto | ![Preto](https://i.imgur.com/AQKn4nY.png) |
| Grafite | ![Grafite](https://i.imgur.com/J7r7GeH.png) |
| Claro | ![Claro](https://i.imgur.com/B6lsL49.png) |
| A cor de destaque do Windows | ![Cor de destaque](https://i.imgur.com/Ilr8YHB.png) |
| Vidro | ![Vidro](https://i.imgur.com/kAsBeR8.png) |
| A opção de vidro (o desfoque do Windows, qualquer cor) | ![A opção de vidro](https://i.imgur.com/fbAnalU.png) |
| Seguindo o modo do Windows (preto no modo escuro) | ![Automático](https://i.imgur.com/wNJKUiA.png) |
| O contrário (claro no modo escuro) | ![Automático invertido](https://i.imgur.com/tMr0Hqo.png) |
| Suas próprias cores | ![Suas próprias cores](https://i.imgur.com/27jYaq7.png) |
| Neon (o Vice da 3.3), com o menu de energia de menu de pausa | ![A ilha passando do Preto para o Neon e o menu de energia abrindo como menu de pausa](https://i.imgur.com/H6UxMXU.gif) |
| As paletas do Neon, com o neon animado | ![O neon da ilha correndo pela borda enquanto passa por Pôr do sol, Miami, Synthwave, Tóxico e Inferno](https://i.imgur.com/vum7r5X.gif) |

### Compatibilidade

Leia antes de abrir uma issue: problemas em algo marcado como **sem
suporte** são fechados sem correção.

| Situação | O quê |
| :--- | :--- |
| **Com suporte** | Windows 11, 64 bits (x64 ou ARM64), em dia com o Windows Update, com um Windhawk atual |
| **Sem suporte** | Windows 10 (a Microsoft encerrou o suporte em 14 de outubro de 2025), Windows de 32 bits, versões do Windows 11 que a Microsoft não atualiza mais, builds Insider |
| **Sem suporte juntos** | Substitutos da barra de tarefas (StartAllBack, ExplorerPatcher e parecidos), outros mods de dock e mods que mudam o visual da barra ou o ocultar automático com a dock ligada |

No Windows 10 ou no Windows de 32 bits ele ainda pode abrir, mas nada ali
é testado nem corrigido.

### Bom saber

* **Com outros mods da barra de tarefas**, escolha "Barra do Windows sem
  mudanças" ou "Barra do Windows só com os apps", e não combine a dock com
  outros mods de dock ou que mudam o visual da barra.
* **Internet só quando você liga** (tudo desligado de início): clima,
  feriados, letras de músicas, agendas, atualizações, imagens nas
  notificações, os pacotes de ícones online, os ícones do clima e o pacote
  de sons Glass da Faísca (uma vez, quando escolhido: 25 arquivos WAV
  pequenos, cerca de 1,3 MB, da CDN do jsDelivr, num commit fixo, cada um
  conferido pelo SHA-256; só os arquivos são pedidos).
* **Backup**: as configurações ficam no Windhawk; exporte um backup nas
  configurações da ilha antes de formatar.

### Contato

Sou o **caliberda**, desenvolvedor brasileiro, e continuo melhorando este
mod: as novas versões trazem só correções de bugs (veja o começo desta
parte). Pode escrever em português.

* **Bugs: só por uma issue no GitHub** (pode ser em português): [relatar um
  bug](https://github.com/ramensoftware/windhawk-mods/issues/new?labels=mod-bug&title=%5BMac%20Island%20%26%20Dock%5D%20&body=Mod%20author%3A%20%40cesarkali%0A%0A).
  Ela já me marca (@cesarkali), então eu vejo, e o GitHub avisa você quando
  sair a versão com a correção. Bugs mandados em outro lugar não têm como
  ser acompanhados lá.
* **Instagram [@cesar.kali](https://www.instagram.com/cesar.kali)**: para
  acompanhar meus projetos.
* **[island.caliberda.com.br](https://island.caliberda.com.br)**: o site do
  mod, cada opção explicada passo a passo, o roadmap e os seus votos.
* **[caliberda.com.br](https://caliberda.com.br)**: meu site, com meus outros
  projetos.

### Créditos

* O código que chega no XAML da barra de tarefas é baseado no
  [**Taskbar tray auto-hide (show on hover)**, do m417z](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/taskbar-tray-show-on-hover.wh.cpp)
  (GPL-3.0).
* Se você reutilizar código deste mod, ou ele inspirou o seu trabalho, dê
  crédito a
  [**Mac Island & Dock by caliberda**](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/mac-island-dock.wh.cpp)
  com esse link (e ao mod do m417z acima, pelo código do XAML da barra). É um
  pedido, não uma condição da licença.
* Inspirado na barra de menus, na central de controle e na Dock do
  **macOS**, e na **Dynamic Island** do iPhone (Apple).
* **Thiago Silva**: a luz e sombra do Liquid Glass como no macOS 27, os
  sliders finos e o círculo branco nos botões ligados.
* **caotu2k5**: a revisão dos textos em vietnamita.
* **11ethann11**: os primeiros textos em francês (#7063).
* **cslavioindo**: os textos em indonésio (#7560).
* **salackij-bit**: os textos em polonês (#7632).
* **notactuallyoak**: os textos em tailandês (#7655).
* **Parkerlu26**: os textos em chinês tradicional (#7698).
* **Pedro** ([pedrospeckv](https://github.com/pedrospeckv)): o código para o
  uso de IA mostrar outros serviços a partir de um arquivo JSON (#7307).
* O tema Neon (Vice na 3.3): inspirado no desktop neon que o
  [**Unknown Tech**](https://www.youtube.com/watch?v=A2qGRvOqDeo) montou com a
  barra e o menu de pausa do [**YASB**](https://github.com/amnweb/yasb).
* Os pacotes de ícones online, baixados quando escolhidos (não fazem parte
  deste mod):
  [**Fluent UI System Icons**](https://github.com/microsoft/fluentui-system-icons),
  da Microsoft (MIT), [**Ionicons**](https://ionic.io/ionicons), da Ionic
  (MIT), [**Lucide**](https://lucide.dev) (ISC),
  [**Tabler Icons**](https://tabler.io/icons) (MIT),
  [**Phosphor**](https://phosphoricons.com) (MIT),
  [**Material Symbols**](https://fonts.google.com/icons), do Google
  (Apache 2.0), [**Bootstrap Icons**](https://icons.getbootstrap.com)
  (MIT), [**Iconoir**](https://iconoir.com) (MIT) e
  [**Heroicons**](https://heroicons.com), da Tailwind Labs (MIT).
* Os conjuntos de ícones do clima, baixados quando escolhidos (não fazem
  parte deste mod): [**Meteocons**](https://github.com/basmilius/weather-icons),
  de Bas Milius (MIT), e
  [**Weather Icons**](https://github.com/erikflowers/weather-icons), de Erik
  Flowers (SIL OFL 1.1).

### Licença

O Mac Island & Dock é software livre, sob a
[GNU General Public License v3.0](https://www.gnu.org/licenses/gpl-3.0.html)
(GPL-3.0): você pode usar, estudar, mudar e compartilhar, e quem
compartilhar uma versão modificada precisa manter a mesma licença e publicar
o código-fonte. Copyright © 2026 caliberda; a parte do XAML da barra,
baseada no mod do m417z, continua com o copyright do m417z, sob a mesma
licença. Os pacotes de ícones online e os conjuntos do clima têm as
próprias licenças (acima).
*/
// ==/WindhawkModReadme==
