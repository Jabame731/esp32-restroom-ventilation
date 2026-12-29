// FOUR-SENSOR WOKWI DEMO ONLY. Synthetic inputs. Never flash to hardware.
#include <Arduino.h>
#include <Wire.h>
const int GREEN=10, REDLED=11, PULSE=12, FAN=13;
bool fan=false;
uint32_t started=0;
int highs=0, lows=0, samples=0;
int mqBuf[3], tgBuf[3];
uint8_t check8(const uint8_t *p){
  uint8_t v=0xff;
  for(int i=0;i<2;i++){
    v^=p[i];
    for(int b=0;b<8;b++) v=(v&128)?(v<<1)^0x31:v<<1;
  }
  return v;
}
bool pairRead(uint8_t addr,uint8_t op,int &a,int &b){
  Wire.beginTransmission(addr); Wire.write(op);
  if(Wire.endTransmission()!=0)return false;
  delay(12);
  if(Wire.requestFrom(addr,(size_t)6)!=6)return false;
  uint8_t x[6];
  for(int i=0;i<6;i++)x[i]=Wire.read();
  if(check8(x)!=x[2]||check8(x+3)!=x[5])return false;
  a=x[0]*256+x[1];b=x[3]*256+x[4];return true;
}
int analogMean(int pin){
  int sum=0;for(int i=0;i<8;i++)sum+=analogRead(pin);
  return (sum+4)/8;
}
int filter3(int *buf,int value){
  if(!samples)buf[0]=buf[1]=buf[2]=value;
  buf[samples%3]=value;
  return (buf[0]+buf[1]+buf[2]+1)/3;
}
int score(int v,int base){return constrain(((v-base)*100+(2048-base)/2)/(2048-base),0,100);}
void setup(){
  Serial.begin(115200);
  for(int p=10;p<=13;p++){pinMode(p,OUTPUT);digitalWrite(p,LOW);}
  Wire.begin(8,9,100000);analogReadResolution(12);delay(500);
  Serial.println("SIM ONLY | MQ and TGS: ADC/filtered/relative | VOC and NOx: mock indices");
}
void loop(){
  uint32_t tick=millis();
  int t=0,h=0,v=0,n=0;
  bool sht=pairRead(0x44,0xfd,t,h);
  // 0xF1 is our simulator proxy for processed indices, not a real SGP41 command.
  bool sgp=pairRead(0x59,0xf1,v,n)&&v>=1&&v<=500&&n>=1&&n<=500;
  int a=analogMean(4),b=analogMean(5);
  bool mq=a>=5&&a<=2080,tg=b>=5&&b<=2080;
  if(!sht||!sgp||!mq||!tg){
    highs=lows=samples=0;
    digitalWrite(GREEN,LOW);digitalWrite(PULSE,HIGH);
    Serial.printf("SIM FAULT | SHT=%d SGP=%d MQ=%d TGS=%d | holding fan=%d\n",sht,sgp,mq,tg,fan);
  }else{
    float temp=-45+175.f*t/65535, rh=constrain(-6+125.f*h/65535,0.f,100.f);
    int af=filter3(mqBuf,a),bf=filter3(tgBuf,b);samples++;
    // Example clean baselines: MQ slider 20, TGS slider 15. Replace with field data.
    int m=score(af,410),w=score(bf,307);
    int votes=(m>=30)+(w>=30)+(v>=150)+(n>=60)+(rh>=70);
    int severe=(m>=80)+(w>=80)+(v>=300)+(n>=200);
    bool high=m>=60||w>=60||v>=220||n>=120||rh>=79.99||votes>=2;
    bool clear=m<=20&&w<=20&&v<=125&&n<=30&&rh<=65.01;
    bool warm=samples<=3;
    const char *state=warm?"WARMUP":severe>=2?"SEVERE":high?"POOR":clear?"NORMAL":"ELEVATED";
    highs=!warm&&high?min(highs+1,3):0;
    lows=!warm&&clear?min(lows+1,3):0;
    if(!fan&&highs==3){fan=true;started=tick;}
    if(fan&&tick-started>=10000&&lows==3)fan=false;
    bool pulse=fan&&tick-started<2000;
    digitalWrite(FAN,fan);digitalWrite(REDLED,fan);digitalWrite(GREEN,!fan&&!warm);
    digitalWrite(PULSE,pulse);
    Serial.printf("SIM %lus %.1fC RH=%.1f MQ=%d/%d/%d TGS=%d/%d/%d VOC=%d NOx=%d %s Fan=%s Pulse=%d\n",
       (unsigned long)(tick/1000),temp,rh,a,af,m,b,bf,w,v,n,state,fan?"ON":"OFF",pulse);
  }
  while(millis()-tick<1000)delay(1);
}
