# SDL 2.32 for the RISC OS port

ioquake3 links SDL 2.32.10 with riscos-mesa's RISC OS drivers, built here from
source so the port can carry fixes riscos-mesa doesn't have yet (the same
arrangement as the DevilutionX port, whose build and first two patches these
are):

```sh
riscos/sdk.sh riscos/sdl2/build.sh   # build/riscos-sdl2-r3d/stage
```

`riscos/cmake/SDL2` then uses `build/riscos-sdl2-r3d/stage` instead of the devkit's
`libSDL2.a` (configure the game's build directory again after building SDL the
first time).

- `overlay/` is riscos-mesa's RISC OS overlay, unchanged: `overlay/SOURCE` says
  which commit. Update it by copying it again from riscos-mesa
  (`tools/sdl-overlay-export.sh`), never by editing it.
- `patches/` are changes on top, to be offered to riscos-mesa. Since 0.2.4 (overlay
  040172a, devkit 20.3.5-28) only two are left: Andy merged the others his own way, and
  they're kept in `retired/` for reference (01 sprite mode word, 02 icon bar Info/Help,
  03 app dir as program name, 05-08 mode change and relative mouse). 04 (RoMac's absolute
  pointer) isn't needed with RoMacs that capture the pointer.
  - `09-info-window-website-link.patch` (this port's; rewritten for Andy's Info window in 0.2.4): a last
    Info row, Website, from the hint `SDL_RISCOS_APP_WEBSITE` (the full
    https URL; shown without the scheme), in dark blue. A Select or Adjust
    click opens it (URI_Dispatch, else Message_URL, else
    `URLOpen_https`, else an error box with the address) and closes the
    menu.
  - `10-riscos-joystick-driver.patch` (this port's; the new driver file is
    under SDL's zlib licence, so it can go to riscos-mesa): a joystick driver,
    `src/joystick/riscos/SDL_riscosjoystick.c`, on the Joystick module's slot
    SWIs (Richard Walker's USBJoystick: `Joystick_Enumerate`, `DeviceInfo`,
    `AxisInfo`, `AxisValues`). It looks for the module once a second while
    it isn't there, and notices pads coming and going from Enumerate's
    generation counter. Axes go in HID usage order and buttons in HID button
    order, with the first hat or D-pad as hat 0: the order SDL's macOS
    driver gives the same pads, so `SDL_gamecontrollerdb.h`'s macOS entries
    are used on RISC OS too. Names come from `SDL_CreateJoystickName` and
    GUIDs are SDL's USB form (bus 3, vendor, product, version). A pad with
    no entry gets a mapping from its axis types and DirectInput's usual
    button order. No rumble yet (USBJoystick has it only as * commands).
    The module's own mouse and keyboard output (Joystick_Control, off
    unless turned on in JoySetup) would come as well, so a game gets both.
    Built by configure (autotools) only; CMake's file lists don't have it.

To change a patch: build once, edit the file in
`build/riscos-sdl2-r3d/SDL-release-2.32.10`, and make the patch again with `diff -u`
against the file as the overlay and the earlier patches leave it (paths
`a/src/...` and `b/src/...`).

## Other ports with copies of these patches

When a patch here changes, tell these sessions so they can make the same change:
riscos-openmw (an unchanged copy, kept in step), riscos-half-life, riscos-rtcw,
riscos-openq4, riscos-dukenukem, riscos-supertuxkart and riscos-doom3; and, for patch 10
only, riscos-flycast from its 0.3 (0.2.0 has its own rojoystick.cpp). Some of them have
diverged since copying (other numbering, extra patches). Find the current list with
`ls -d ~/code/riscos-*/riscos/sdl2/patches`.
