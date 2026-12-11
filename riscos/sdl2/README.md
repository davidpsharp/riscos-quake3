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
- `patches/` are changes on top, to be offered to riscos-mesa:
  - `01-riscos5-sprite-mode-word.patch` (DevilutionX's): a desktop window on a
    64K or 16M colour desktop was plotted at half width and double height.
  - `02-iconbar-menu-info-help.patch` (DevilutionX's): the icon bar menu has
    Info (an "About this program" window), Help (opens the application's
    `!Help`) and Quit. The Info fields come from the hints
    `SDL_RISCOS_APP_PURPOSE`, `SDL_RISCOS_APP_AUTHOR`,
    `SDL_RISCOS_APP_PORTED_BY` and `SDL_RISCOS_APP_VERSION`, which
    `ioq3/code/sdl/sdl_glimp.c` sets.
  - `03-app-dir-as-program-name.patch` (this port's): when the program's name
    is the application directory itself, which is what UnixLib gives a
    program started by its `!Run`, it is taken as the application. SDL took
    its parent instead, so the task was called `!RunImage`, the icon bar icon
    was the generic one and Help found no `!Help`.
  - `09-info-window-website-link.patch` (this port's, on top of 02): a last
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
