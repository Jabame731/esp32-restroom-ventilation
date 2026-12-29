// Original Wokwi teaching model. Graphics represent state, not measurements.
#include "wokwi-api.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h>
#define W 108
#define H 34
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

// Two equal 10k resistors. Wokwi needs an explicit analog midpoint.
static pin_t hi,mid,gnd;
static void update(void *p){
  float v=pin_adc_read(hi);
  pin_dac_write(mid,v*0.5f);
}
void chip_init(void){
  panel();
  hi=pin_init("HI",ANALOG);mid=pin_init("MID",ANALOG);gnd=pin_init("GND",INPUT);
  rect(0,0,W,H,0x112438);
  rect(3,16,W-6,2,0xc9d4da);
  for(int x=9;x<85;x+=53){
    rect(x,9,38,16,0x8ed3e5);
    for(int i=0;i<5;i++)rect(x+4+7*i,9,3,16,i==3?0xc83522:(i==1||i==2)?0x151617:0x753824);
  }
  disk(54,17,4,0xffad43);show();repeat(update,30000);
}
