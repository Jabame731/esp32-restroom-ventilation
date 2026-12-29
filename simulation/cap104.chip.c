// Original Wokwi teaching model. Graphics represent state, not measurements.
#include "wokwi-api.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h>
#define W 32
#define H 32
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

// Visual ceramic bypass or filter capacitor. No transient simulation.
void chip_init(void){
  panel();pin_init("A",INPUT);pin_init("B",INPUT);
  rect(0,0,W,H,0x1b2933);
  rect(9,16,2,15,0xc5c8cb);rect(21,16,2,15,0xc5c8cb);
  disk(16,13,12,0xe58b20);
  rect(9,10,1,7,0x462309);rect(12,10,5,7,0x462309);rect(13,11,3,5,0xe58b20);
  rect(19,10,1,5,0x462309);rect(22,10,1,7,0x462309);rect(19,14,4,1,0x462309);show();
}
