// Original Wokwi teaching model. Graphics represent state, not measurements.
#include "wokwi-api.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h>
#define W 104
#define H 68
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

// Logical equivalent of the Adafruit 5648 low-side output.
// The clamp diode is drawn only. Wokwi does not calculate inductive spikes.
static pin_t vin,gnd,in,plus,minus;
static int last=-1;
static void update(void *p){
  bool supply=pin_read(vin);
  bool active=supply&&pin_read(in);
  int state=supply*2+active;
  if(last==state)return;
  last=state;
  pin_write(plus,supply);
  pin_write(minus,!active);
  rect(0,0,W,H,0x142530);
  rect(2,14,20,41,0xe8e2cb);
  for(int i=0;i<3;i++)rect(4,19+i*13,10,4,0x978b72);
  rect(33,18,21,23,0x090e14);
  for(int i=0;i<3;i++)rect(35+7*i,40,3,6,0xb8bec4);
  rect(61,12,10,42,0xb1afb1);
  rect(59,17,14,32,0x080f16);rect(59,20,14,4,0xd1d9de);
  for(int i=0;i<2;i++){rect(79,6+i*29,24,27,0xebe6d5);rect(83,11+i*29,17,7,0xaea288);}
  disk(10,7,4,supply?0x54efb9:0x60656c);
  disk(10,61,4,active?0xff4826:0x60656c);
  show();
}
void chip_init(void){
  panel();
  vin=pin_init("V+",INPUT_PULLDOWN);gnd=pin_init("GND",INPUT);
  in=pin_init("IN",INPUT_PULLDOWN);
  plus=pin_init("OUT+",OUTPUT_LOW);minus=pin_init("OUT-",OUTPUT_HIGH);
  repeat(update,20000);
}
