// Original Wokwi teaching model. Graphics represent state, not measurements.
#include "wokwi-api.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h>
#define W 98
#define H 76
static uint32_t pixels[H][W];
static buffer_t display;
static void panel(void){
  uint32_t w,h;
  display=framebuffer_init(&w,&h);
}
static void dot(int x,int y,uint32_t rgb){
  if(x>=0 && x<W && y>=0 && y<H)
    pixels[y][x]=0xff000000u|((rgb&255)<<16)|(rgb&0xff00)|(rgb>>16);
}
static void rect(int x,int y,int w,int h,uint32_t color){
  for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) dot(i,j,color);
}
static void disk(int cx,int cy,int r,uint32_t color){
  for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++)if(x*x+y*y<=r*r)dot(cx+x,cy+y,color);
}
static void show(void){buffer_write(display,0,pixels,sizeof pixels);}
static void repeat(void (*fn)(void*),uint32_t us){
  const timer_config_t cfg={.callback=fn,.user_data=NULL};
  timer_start(timer_init(&cfg),us,true);
}

static pin_t ao,vcc,gnd;
static uint32_t response;
static int last=-1;
static void update(void *p){
  int level=pin_read(vcc)?attr_read(response):0;
  if(last==level)return;
  last=level;
  pin_dac_write(ao,level*0.05f);
  rect(0,0,W,H,0x006050);
  disk(44,35,30,0x899597);disk(44,35,27,0xe3e2d8);
  for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)disk(44+i*12,35+j*12,3,0x242a30);
  rect(7,25,8,19,0xbfcac8);
  disk(85,12,5,level>0?0x56e89e:0x345466);
  rect(5,69,88,4,0x162f45);rect(5,69,88*level/100,4,level>=70?0xff7a50:0x50dabb);
  show();
}
void chip_init(void){
  panel();
  vcc=pin_init("VCC",INPUT_PULLDOWN);gnd=pin_init("GND",INPUT);
  ao=pin_init("VOUT",ANALOG);
  response=attr_init("odor",15);
  repeat(update,100000);
}
