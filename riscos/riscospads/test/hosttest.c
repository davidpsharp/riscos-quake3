/* Host test: riscospads against the host SDL 2, with a fake USBJoystick
   giving a USB Xbox One pad as RoWin presents it (no SDL mapping, so the
   generic one). Prints the SDL buttons each input gives.
     cd riscos/riscospads/test
     cc -I . -I .. $(sdl2-config --cflags) hosttest.c $(sdl2-config --libs) -o hosttest
     SDL_VIDEODRIVER=dummy ./hosttest */
#include "riscos_pads.c"
/* Fake USBJoystick: rol-run's Xbox One pad as RoWin gives it (generic mapping) */
static pad_device_info dev;
static pad_axis_info ax[8];
static Sint32 vals[8];
static Uint32 btns;
_kernel_oserror *_kernel_swi(int swi, _kernel_swi_regs *in, _kernel_swi_regs *out) {
  switch (swi) {
  case Joystick_Enumerate: out->r[0]=1; out->r[1]=1; return 0;
  case Joystick_DeviceInfo: out->r[2]=(intptr_t)&dev; return 0;
  case Joystick_AxisInfo: out->r[1]=sizeof(pad_axis_info); out->r[2]=8; out->r[3]=(intptr_t)ax; return 0;
  case Joystick_AxisValues: out->r[2]=8; out->r[3]=(intptr_t)vals; out->r[4]=btns; return 0;
  }
  static _kernel_oserror e; return &e;
}
static const char *bn[]={"A","B","X","Y","BACK","GUIDE","START","LSTICK","RSTICK","LB","RB","UP","DOWN","LEFT","RIGHT"};
static void show(const char *what, SDL_GameController *gc) {
  int i; SDL_GameControllerUpdate();
  printf("%-10s ->", what);
  for (i=0;i<15;i++) if (SDL_GameControllerGetButton(gc,i)) printf(" %s", bn[i]);
  printf("\n");
}
int main(void) {
  int i; static const Uint32 types[6]={5,6,7,8,9,10};
  dev.vendor_id=0x045e; dev.product_id=0x02ff; dev.num_axes=8; dev.num_buttons=12; dev.num_hats=1; dev.product="Controller (Xbox One For Windows)";
  for(i=0;i<6;i++){ax[i].hid_usage_page=1;ax[i].hid_usage=0x30+i;ax[i].type=types[i];ax[i].min=0;ax[i].mid=128;ax[i].max=255;vals[i]=128;}
  vals[2]=vals[5]=0;
  for(i=6;i<8;i++){ax[i].hid_usage_page=1;ax[i].hid_usage=0x39;ax[i].type=i-5;ax[i].min=-1;ax[i].max=1;ax[i].is_digital=1;}
  SDL_Init(SDL_INIT_GAMECONTROLLER);
  RISCOS_Pads_Poll();
  SDL_GameController *gc=0;
  for(i=0;i<SDL_NumJoysticks();i++) if(SDL_JoystickIsVirtual(i)) gc=SDL_GameControllerOpen(i);
  if(!gc){printf("no controller\n");return 1;}
  printf("mapping: %s\n", SDL_GameControllerMapping(gc));
  vals[7]=-1; show("hat up",gc); vals[7]=1; show("hat down",gc); vals[7]=0;
  vals[6]=-1; show("hat left",gc); vals[6]=1; show("hat right",gc); vals[6]=0;
  static const char *pn[]={"A","B","X","Y","LB","RB","LT","RT","Back","Start","LS","RS"};
  for(i=0;i<12;i++){btns=1u<<i; show(pn[i],gc);} btns=0;
  return 0;
}
