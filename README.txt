INSTINCT CO-OP - the campaign for up to 4 players over the internet
===================================================================
(Česky: NAVOD.txt, 日本語: README.ja.txt. The language is switched at the top right of the launcher.
Japanese also translates the game itself: menu, subtitles, comics and missions.)

Every player needs:
  - the game Instinct installed from Steam (started at least once),
  - this launcher: Windows = instinct-coop.exe, Linux = instinct-coop
Everyone must have the SAME version of the launcher.

How to play
  1. Host: pick a chapter -> Host -> wait until it is ready -> Copy code
     and send the code to your friends.
  2. Others: paste the code -> Join, and wait.
  3. When everyone is on the list, the host presses "Start the game".
     It starts by itself for the others.
No router setup and no account are needed. The host's code stays the same next time.
Anyone who knows the code can join, so do not post it publicly.

The launcher contains no files from the game. Everything it needs it makes from your own
copy during the first start, which takes a few minutes. The original game in Steam is not
changed: co-op has its own folder "Instinct Coop" next to it and needs about 1.5 GB more.
To uninstall, delete that folder.

Windows: confirm the Windows prompts on the first start (the DirectPlay feature and
OpenAL sound). The program is not signed, so SmartScreen may warn you:
"More info" -> "Run anyway".
Linux: you need Steam with Proton 11.0 (Library -> Tools), curl and cabextract.
Make the file executable (chmod +x instinct-coop).
AMD cards on Windows: the game crashes on the Windows driver, so the launcher turns on
Mesa (a one-time 64 MB download). You can switch it in Settings.

In the game
  The mission starts when everyone has loaded it (2 minutes at most).
  Intro pictures: Space = next page, Enter = skip (for everyone).
  A downed player stays on the ground. Hold E next to them for 3 seconds to help them up.
  After 45 seconds they get up alone with 25 health. The mission fails when all are down.
  Only the host can save and load (F5 / F8 or the menu). The others reconnect by
  themselves in about 10 seconds. When someone joins during the game, the current part
  starts again for everyone.
  The game also saves itself about every 4 minutes when it is calm. It keeps the last 8
  of these positions and never deletes your own saves.

Default keys (you can change them on the Keys tab)
  Shift ........ sprint, double tap and hold = tactical sprint; C while sprinting = slide
  Right mouse .. aim down sights
  Q ............ second weapon in the left hand
  Ctrl ......... slow motion for everyone, shared energy
  V ............ dive the way you are moving
  F ............ quick melee
  Middle mouse . ping a place, enemy or item for the others
  Z (or Y), X .. lean left, lean right
  Tab .......... statistics
  H ............ the way to the goal or to the switch that opens a locked door
  F11 .......... old / new graphics

Survival (enemy waves) is at the bottom of the chapter list, for 1 to 4 players.
Every mod can be turned off on the Mods tab. The host decides about most of them,
the ones that affect only you say so.

If something does not work, look into coop.log in the "Instinct Coop" folder.

License: GNU GPL v3 (LICENSE.txt). Source code: https://github.com/Gelluithor/instinct-coop
This is an unofficial fan project. Instinct and all its content belong to their owners.
Components: iroh, tokio, egui, stb_image, Oswald, Cantarell and M PLUS fonts (SIL OFL), DejaVu.
Downloaded only when needed: FFmpeg, Mesa, OpenAL, winetricks.
