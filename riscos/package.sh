#!/bin/sh
# RISC OS port, copyright David Sharp 2026, GPL 2
# Makes build/riscos/app/!ioquake3 from the build: run in the q3-riscos image after build.sh.
#   riscos/sdk.sh riscos/package.sh
set -e
cd /work
# The version, from the source; !Help must say the same
V=$(sed -n 's/^#define RISCOS_PORT_VERSION "\(.*\)"/\1/p' ioq3/code/qcommon/q_platform.h)
D=$(sed -n 's/^#define RISCOS_PORT_DATE "\(.*\)"/\1/p' ioq3/code/qcommon/q_platform.h)
grep -q "^Version $V ($D)\$" "riscos/app/!ioquake3/!Help,fff" || { echo "!Help doesn't say Version $V ($D)" >&2; exit 1; }
B=${B:-build/riscos-r3d}   # as build.sh
A=$B/app/!ioquake3
rm -rf $B/app && mkdir -p $B/app
cp -r riscos/app/!ioquake3 $B/app/
arm-riscos-gnueabihf-strip -o $B/ioquake3.stripped $B/RelWithDebInfo/ioquake3
# a mixed program (RISCOS_MIXED) stays an ELF, which !SharedLibs runs; a static one is made AIF
if grep -q '^RISCOS_MIXED:BOOL=ON' $B/CMakeCache.txt; then
  $RCD_DIR/checks/check-mixed-package.sh $B/RelWithDebInfo/ioquake3 "$RISCOS_DEVKIT/riscos/!MesaLibs/lib" >/dev/null
  cp $B/ioquake3.stripped "$A/!RunImage,e1f"
else
  elf2aif -e $B/ioquake3.stripped "$A/!RunImage,ff8" >/dev/null
fi
cp $RISCOS_TOOLCHAIN/riscos/PThrTicker,ffa $A/ 2>/dev/null || cp $RISCOS_DEVKIT/riscos/PThrTicker,ffa $A/
# the launcher, which !Run uses to fetch the free demo when there's no game data
sh riscos/launcher/build.sh >/dev/null
cp build/launcher/Launcher,ff8 $A/
mkdir -p $A/demoq3
[ -f data/qbase/demoq3/zz-ioq3-vm.pk3 ] && cp data/qbase/demoq3/zz-ioq3-vm.pk3 $A/demoq3/
cp $RISCOS_DEVKIT/LICENCES.txt "$A/Licences,fff" 2>/dev/null || true
# USBJoystick (game pads), which !Run loads if !System hasn't it, and its licence
cp riscos/usbjoystick/USBJoystick,ffa $A/
{ printf '\n\nUSBJoystick 0.26 (Richard Walker, gitlab.riscosopen.org/rwalker/usbjoystick)\n\n'; cat riscos/usbjoystick/LICENSE; } >> "$A/Licences,fff"
cp ioq3/COPYING.txt "$A/COPYING,fff"
python3 $RCD_DIR/package/rozip.py $B/ioquake3-riscos-$V.zip -C $B/app "!ioquake3"
rm -f $B/ioquake3-riscos.zip
ls -l $A $B/ioquake3-riscos-$V.zip
