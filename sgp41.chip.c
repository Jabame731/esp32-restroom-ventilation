// Original Wokwi teaching model. Graphics represent state, not measurements.
#include "wokwi-api.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h>
#define W 92
#define H 60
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

// Mock processed VOC and NOx indices, using a simulation-only command.
static uint32_t temp,rh;
static pin_t supply,ground;
static uint8_t data[6],indexByte;
static bool ready;
static void encode(int i,uint16_t word){
  data[i]=word>>8;
  data[i+1]=word&255;
  uint8_t crc=255;
  for(int j=i;j<i+2;j++){
    crc^=data[j];
    for(int bit=0;bit<8;bit++)crc=crc&128?(crc<<1)^0x31:crc<<1;
  }
  data[i+2]=crc;
}
static bool connect59(void *p,uint32_t addr,bool rd){
  indexByte=0;
  return pin_read(supply) && (!rd || ready);
}
static bool cmd(void *p,uint8_t op){
  ready=(op==0xf1);
  if(!ready)return false;
  int t=attr_read(temp),h=attr_read(rh);
  encode(0,t);encode(3,h);
  rect(0,0,W,H,0x553277);
  rect(33,6,26,23,0xc9c4b7);rect(37,9,18,16,0x191727);
  disk(46,17,4,0x999282);
  for(int k=0;k<4;k++) disk(8,9+14*k,4,0xfde2a3);
  rect(18,35,65,7,0x20172b);rect(18,46,65,7,0x20172b);
  rect(18,35,1+t*64/500,7,0x49f2da);rect(18,46,1+h*64/500,7,0xffae56);
  show();
  return true;
}
static uint8_t readbyte(void *p){return indexByte<6?data[indexByte++]:255;}
static void stop59(void *p){if(indexByte==6)ready=false;}
void chip_init(void){
  panel();
  supply=pin_init("VIN",INPUT_PULLDOWN);ground=pin_init("GND",INPUT);
  temp=attr_init("voc",100);rh=attr_init("nox",1);
  const i2c_config_t cfg={
    .address=0x59,.sda=pin_init("SDA",INPUT_PULLUP),.scl=pin_init("SCL",INPUT_PULLUP),
    .connect=connect59,.read=readbyte,.write=cmd,.disconnect=stop59,.user_data=NULL
  };
  i2c_init(&cfg);cmd(NULL,0xf1);
}
