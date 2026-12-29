// Original Wokwi teaching model. Graphics represent state, not measurements.
#include "wokwi-api.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h>
#define W 84
#define H 84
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

void chip_init(void){
  panel();
  pin_init("P1",OUTPUT_HIGH);pin_init("P2",OUTPUT_HIGH);
  pin_init("G1",INPUT);pin_init("G2",OUTPUT_LOW);
  rect(0,0,W,H,0x263747);
  rect(1,29,19,27,0xabb7c2);rect(4,33,6,5,0x32495c);rect(4,46,6,5,0x32495c);
  rect(19,25,16,35,0x179465);
  for(int k=0;k<2;k++){
    disk(27,34+16*k,5,0xcbdbdc);
    rect(34,32+k*16,11,4,k?0x101214:0xe8322d);
    rect(42,14+k*34,4,22,k?0x101214:0xe8322d);
    rect(46,5+k*44,36,30,0xc6d3d8);
    for(int j=0;j<3;j++)rect(48+j*11,9+k*44,9,21,0xff862c);
  }
  show();
}
