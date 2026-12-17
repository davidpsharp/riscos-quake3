# Backlog

Not started; waiting for a go-ahead.

- **ARMX6 (Cortex-A9) crash with the JIT** ([issue 1](https://github.com/davidpsharp/riscos-quake3/issues/1)).
  Andy Youll: menus fine, a few frames of a match, then it closes with no error; fine with
  `vm_game 1`, `vm_cgame 1`, `vm_ui 1`. Found so far (16 Dec 2026):
  - The game binary has no `sdiv`/`udiv` or VFPv4.
  - On a Pi 2 (Cortex-A7), all the code the JIT generated for ui, cgame and qagame decodes
    as plain ARMv7 plus single-precision VFP. That's nothing the A9 lacks.
  - The JIT plays the benchmark and a bot match on the Pi 2.
  - Suspects: making new code visible on the i.MX6 (its PL310 L2 cache and the A9's branch
    predictor, after `OS_SynchroniseCodeAreas`), or whether heap memory can run code there.
  - Waiting for Andy's `stderr`, `qconsole.log` (`+set logfile 2`), a run with only
    `vm_cgame 1` and one with only `vm_game 1`, and any crash dump.
  - No ARMX6-specific workaround (such as choosing the interpreter by CPU) until the cause
    is known (David).
- **Sound through SharedSoundBuffer only.** OpenAL Soft normally plays through UnixLib's
  `/dev/dsp` and DigitalRenderer. Not yet tried: whether OpenAL gives way to SDL's `riscos`
  driver when only SharedSoundBuffer and StreamManager are installed.
- **Rumble (force feedback) on USB pads.** Not wanted yet. Three parts:
  - **USBJoystick:** 0.26 has rumble only as `*` commands, with no call a program can make.
    Ask Richard Walker for one.
  - **riscospads:** with such a call, use the rumble hook of SDL's virtual joysticks
    (`SDL_VirtualJoystickDesc.Rumble`). Every SDL port using riscospads then gets
    `SDL_GameControllerRumble`, and copy-holders need to be told.
  - **Quake 3:** ioquake3 has no rumble of its own (no `SDL_GameControllerRumble` or
    `SDL_Haptic` calls). Add some, for being hit, firing and landing, with a cvar to turn it
    off.

Dropped (16 Dec 2026):
- Moving our Mesa speed patches to newer devkits: the game uses Andy's !MesaLibs unchanged.
- Timing the main line on a Pi 3 against v0.1.2: done (README, Performance).
- RTCW's console-key fix: not needed (17 Dec 2026). On a Pi 2 with 0.2.13 and Andy's SDL
  (!MesaLibs -29), the key left of 1 opened and shut the console once a press, four presses
  in a row, in a window and full screen (checked with `in_keyboardDebug 1` and an `echo`
  typed into the console).
