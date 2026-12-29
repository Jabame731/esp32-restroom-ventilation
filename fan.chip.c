// Original Wokwi teaching model. Graphics represent state, not measurements.
#include "wokwi-api.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h>
#define W 132
#define H 132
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

static pin_t red,black;
static int phase=0,prev=-1;
static void update(void *p){
  int run=pin_read(red)&&!pin_read(black);
  if(!run && prev==0)return;
  prev=run;
  rect(0,0,W,H,0x12202c);
  for(int i=0;i<4;i++){
    int x=i%2?121:10,y=i<2?10:121;
    disk(x,y,7,0x6f8191);disk(x,y,5,0x08111b);
  }
  disk(66,66,63,run?0x28edba:0x60758a);
  disk(66,66,60,0x071218);
  for(int i=0;i<7;i++){
    float a=6.2831853f*(i/7.0f+phase/112.0f);
    for(int k=0;k<=20;k++){
      float t=k/20.f,ang=a+0.74f*t;
      int r=16+30*t,x=66+r*cosf(ang),y=66+r*sinf(ang);
      disk(x,y,6+7*t,run?0x2e8996:0x3f5265);
      disk(x+1,y+1,4+7*t,run?0x88d8d6:0x8196a8);
    }
  }
  disk(66,66,21,0x142632);disk(66,66,17,0xc7d9e6);
  disk(66,66,12,run?0x099b75:0x394b59);
  if(run)phase=(phase+3)%112;
  show();
}
void chip_init(void){
  panel();
  red=pin_init("RED",INPUT_PULLDOWN);black=pin_init("BLACK",INPUT_PULLUP);
  repeat(update,64000);
}
