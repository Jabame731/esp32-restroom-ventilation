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

// Model the high precision measurement transaction used by this sketch.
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
static bool connect44(void *p,uint32_t addr,bool rd){
  indexByte=0;
  return pin_read(supply) && (!rd || ready);
}
static bool cmd(void *p,uint8_t op){
  ready=(op==0xfd);
  if(!ready)return false;
  int t=attr_read(temp),h=attr_read(rh);
  encode(0,((t+45)*65535+87)/175);
  encode(3,((h+6)*65535+62)/125);
  rect(0,0,W,H,0x182934);
  for(int i=0;i<4;i++){
    int x=i%2?83:8,y=i<2?8:51;
    disk(x,y,6,0xe6be65);disk(x,y,4,0x111b20);
  }
  rect(4,19,13,22,0xf6f4e8);rect(75,19,13,22,0xf6f4e8);
  rect(34,17,24,25,0x976e34);rect(36,19,20,21,0x131920);
  rect(40,22,7,7,0x788997);
  rect(21,7,t,4,0xff926a);rect(21,49,h/2,4,0x4cdbf9);
  show();
  return true;
}
static uint8_t readbyte(void *p){return indexByte<6?data[indexByte++]:255;}
static void stop44(void *p){if(indexByte==6)ready=false;}
void chip_init(void){
  panel();
  supply=pin_init("VIN",INPUT_PULLDOWN);ground=pin_init("GND",INPUT);
  temp=attr_init("temperature",27);rh=attr_init("humidity",48);
  const i2c_config_t cfg={
    .address=0x44,.sda=pin_init("SDA",INPUT_PULLUP),.scl=pin_init("SCL",INPUT_PULLUP),
    .connect=connect44,.read=readbyte,.write=cmd,.disconnect=stop44,.user_data=NULL
  };
  i2c_init(&cfg);cmd(NULL,0xfd);
}
