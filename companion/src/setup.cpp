#include "setup.h"
#include "display.h"
#include "screens.h"
#include "config.h"
#include <Preferences.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Arduino_GFX_Library.h>
static Config C; Config& cfg(){ return C; }
void cfgLoad(){
  Preferences p; p.begin("petisland", true);
  C.pet=p.getString("pet",C.pet); C.owner=p.getString("owner","");
  C.ssid=p.getString("ssid",C.ssid); C.pass=p.getString("pass","");
  C.trait=p.getString("trait",C.trait);
  C.brightness=p.getInt("bright",80); C.configured=p.getBool("done",false);
  C.spriteColor=p.getInt("scolor",0); C.spriteEars=p.getInt("sears",0);
  C.spriteAcc=p.getInt("sacc",0);
  p.end();
}
void cfgSave(){
  Preferences p; p.begin("petisland", false);
  p.putString("pet",C.pet); p.putString("owner",C.owner);
  p.putString("ssid",C.ssid); p.putString("pass",C.pass);
  p.putString("trait",C.trait); p.putInt("bright",C.brightness);
  p.putInt("scolor",C.spriteColor); p.putInt("sears",C.spriteEars);
  p.putInt("sacc",C.spriteAcc);
  p.putBool("done",C.configured); p.end();
}
void cfgReset(){ Preferences p; p.begin("petisland",false); p.clear(); p.end(); }

static const uint16_t BG=0x10A2,INK=0xFFFF,DIM=0xAD75,KEY=0x2945,ACC=0x07E0;
static int step=0; static String entry; static bool shift=true;
static String nets[6]; static int netCount=0;
static const char* TRAITS[]={
 "cheerful and dramatic about snacks","sleepy, dry-witted, secretly kind",
 "curious about everything, asks questions","proud, competitive, loves winning",
 "gentle, poetic, notices small things","chaotic gremlin energy, harmless pranks"};
static int traitIdx=0;
void wizardBegin(){ step=0; entry=""; shift=true; }
static void title(Arduino_GFX* g,const char* t,const char* sub){
  g->fillScreen(BG); g->setTextColor(INK); g->setTextSize(3);
  g->setCursor(30,26); g->print(t);
  g->setTextColor(DIM); g->setTextSize(2);
  g->setCursor(30,66); g->print(sub);
}
static const char* ROWS[]={"1234567890","qwertyuiop","asdfghjkl","zxcvbnm"};
static void drawKeyboard(Arduino_GFX* g,bool mask){
  g->fillRoundRect(30,100,420,48,8,KEY);
  g->setTextColor(INK); g->setTextSize(3); g->setCursor(45,112);
  g->print(mask?String("********").substring(0,min(8,(int)entry.length())):entry);
  for(int r=0;r<4;r++){
    int n=strlen(ROWS[r]), w=420/10;
    for(int i=0;i<n;i++){
      int x=30+i*w+(10-n)*w/2, y=165+r*58;
      g->fillRoundRect(x+2,y,w-4,50,6,KEY);
      g->setTextSize(2); g->setCursor(x+15,y+16);
      char c=ROWS[r][i]; if(shift&&c>='a') c-=32;
      g->print(c);
    }
  }
  int y=397;
  g->fillRoundRect(30,y,90,56,6,shift?ACC:KEY);
  g->setTextColor(INK); g->setCursor(48,y+18); g->print("SHIFT");
  g->fillRoundRect(130,y,110,56,6,KEY); g->setCursor(160,y+18); g->print("space");
  g->fillRoundRect(250,y,90,56,6,KEY); g->setCursor(282,y+18); g->print("del");
  g->fillRoundRect(350,y,100,56,6,ACC); g->setCursor(378,y+18); g->print("DONE");
}
// returns 1 when DONE tapped
static int kbTouch(int x,int y){
  if(y>=397){
    if(x<120) shift=!shift;
    else if(x<240) entry+=" ";
    else if(x<340){ if(entry.length()) entry.remove(entry.length()-1); }
    else return 1;
    return 0;
  }
  for(int r=0;r<4;r++){
    int n=strlen(ROWS[r]), w=42, yy=165+r*58;
    if(y<yy||y>yy+50) continue;
    int i=(x-30-(10-n)*w/2)/w;
    if(i>=0&&i<n&&entry.length()<90){ char c=ROWS[r][i]; if(shift&&c>='a')c-=32; entry+=c; shift=false; }
  }
  return 0;
}
void wizardDraw(){
  Arduino_GFX* g=gfx(); if(!g) return;
  if(step==0){ title(g,"Welcome to Pet Island!","tap to hatch your pet");
    drawPet(240,260,16,false,0xFD20); return; }
  if(step==1){ title(g,"Name your pet",""); drawKeyboard(g,false); return; }
  if(step==2){ title(g,"Your name","so friends know whose pet"); drawKeyboard(g,false); return; }
  if(step==3){ title(g,"Pick the island Wi-Fi","tap your hub network");
    for(int i=0;i<netCount;i++){ int y=110+i*56;
      g->fillRoundRect(30,y,420,46,8,KEY); g->setTextColor(INK);
      g->setTextSize(2); g->setCursor(48,y+14); g->print(nets[i]); }
    if(!netCount){ g->setTextColor(DIM); g->setCursor(30,120);
      g->print("none found - tap to rescan"); }
    return; }
  if(step==4){ title(g,"Island password",C.ssid.c_str()); drawKeyboard(g,true); return; }
  if(step==5){ title(g,"Pick a personality","tap to cycle, DONE to finish");
    drawPetEx(240,190,12,false,C.spriteColor,C.spriteEars,C.spriteAcc);
    g->fillRoundRect(30,300,420,70,8,KEY); g->setTextColor(INK);
    g->setTextSize(2); g->setCursor(48,325); g->print(TRAITS[traitIdx]);
    g->fillRoundRect(150,395,180,56,8,ACC); g->setCursor(215,413); g->print("DONE");
    return; }
  if(step==6){ title(g,"Style your pet","tap a row to change it");
    drawPetEx(240,185,13,false,C.spriteColor,C.spriteEars,C.spriteAcc);
    const char* rows[]={"color","ears","accessory"};
    const char* ears[]={"pointy","floppy","sprout"};
    const char* acc[]={"none","bow","hat","glasses"};
    for(int i=0;i<3;i++){ int y=275+i*52;
      g->fillRoundRect(60,y,360,44,8,KEY); g->setTextColor(INK);
      g->setTextSize(2); g->setCursor(80,y+14); g->print(rows[i]);
      g->setCursor(300,y+14);
      if(i==0) g->printf("#%d",C.spriteColor+1);
      else if(i==1) g->print(ears[C.spriteEars]);
      else g->print(acc[C.spriteAcc]); }
    g->fillRoundRect(150,435,180,40,8,ACC); g->setCursor(215,447); g->print("DONE");
    return; }
  if(step==7){ title(g,"Hub pairing code","shown on the hub screen");
    drawKeyboard(g,false); return; }
  title(g,"All set!",(C.pet+" joins the island").c_str());
  drawPetEx(240,260,16,false,C.spriteColor,C.spriteEars,C.spriteAcc);
}
static void scanNets(){
  WiFi.mode(WIFI_STA); WiFi.disconnect();
  int n=WiFi.scanNetworks(); netCount=0;
  for(int i=0;i<n&&netCount<6;i++){
    String s=WiFi.SSID(i); if(!s.length()) continue;
    bool dup=false; for(int j=0;j<netCount;j++) if(nets[j]==s) dup=true;
    if(!dup) nets[netCount++]=s;
  }
}
static void finish(){
  C.trait=TRAITS[traitIdx]; C.configured=true; cfgSave();
  WiFi.begin(C.ssid.c_str(),C.pass.c_str());
  unsigned long t0=millis();
  while(WiFi.status()!=WL_CONNECTED&&millis()-t0<20000) delay(250);
  if(WiFi.status()==WL_CONNECTED){
    HTTPClient http;
    http.begin(String("http://")+BRAIN_HOST+":"+BRAIN_PORT+"/register");
    http.addHeader("Content-Type","application/json");
    JsonDocument d; d["name"]=C.pet; d["owner"]=C.owner;
    d["personality"]="You are "+C.pet+", a pixel pet on "+C.owner+
      "'s desk. You are "+C.trait+".";
    d["pair_code"]=C.pairCode;
    JsonObject sp=d["sprite"].to<JsonObject>();
    sp["color"]=C.spriteColor; sp["ears"]=C.spriteEars; sp["accessory"]=C.spriteAcc;
    String b; serializeJson(d,b);
    Serial.printf("register -> %d\n",http.POST(b)); http.end();
  }
  step=8;
}
bool wizardTouch(int x,int y){
  if(step==0){ step=1; entry=""; shift=true; }
  else if(step==1){ if(kbTouch(x,y)&&entry.length()){ C.pet=entry; entry=""; shift=true; step=2; } }
  else if(step==2){ if(kbTouch(x,y)&&entry.length()){ C.owner=entry; scanNets(); step=3; } }
  else if(step==3){
    if(!netCount){ scanNets(); }
    else { int i=(y-110)/56; if(i>=0&&i<netCount){ C.ssid=nets[i]; entry=""; shift=false; step=4; } }
  }
  else if(step==4){ if(kbTouch(x,y)){ C.pass=entry; step=5; } }
  else if(step==5){ if(y>395) step=6; else traitIdx=(traitIdx+1)%6; }
  else if(step==6){
    if(y>435){ entry=""; shift=false; step=7; }
    else { int i=(y-275)/52;
      if(i==0) C.spriteColor=(C.spriteColor+1)%6;
      else if(i==1) C.spriteEars=(C.spriteEars+1)%3;
      else if(i==2) C.spriteAcc=(C.spriteAcc+1)%4; } }
  else if(step==7){ if(kbTouch(x,y)){ C.pairCode=entry; finish(); } }
  else if(step==8) return true;
  wizardDraw(); return false;
}
void drawSettings(const PetState& s){
  Arduino_GFX* g=gfx(); if(!g) return;
  title(g,"Settings",(C.pet+" - "+C.owner).c_str());
  const char* rows[]={"brightness","re-run setup","factory reset","close"};
  for(int i=0;i<4;i++){ int y=120+i*76;
    g->fillRoundRect(30,y,420,62,8,i==2?0x6000:KEY);
    g->setTextColor(INK); g->setTextSize(2); g->setCursor(48,y+22);
    g->print(rows[i]);
    if(i==0){ g->setCursor(360,y+22); g->printf("%d%%",C.brightness); } }
  g->setTextColor(DIM); g->setCursor(30,440);
  g->printf("island: %s",C.ssid.c_str());
}
int settingsTouch(int x,int y){
  int i=(y-120)/76; if(i<0||i>3) return 0;
  if(i==0){ C.brightness=C.brightness>=100?20:C.brightness+30;
    if(C.brightness>100)C.brightness=100; cfgSave();
    displaySetBrightness(C.brightness); drawSettings(PetState()); return 2; }
  if(i==1) return 3; if(i==2) return 4; return 1;
}
static String kbTitle;
void kbBegin(const String& t,const String& initial){ kbTitle=t; entry=initial; shift=true; }
void kbDraw(){ Arduino_GFX* g=gfx(); if(!g) return;
  title(g,kbTitle.c_str(),"tap DONE when finished"); drawKeyboard(g,false); }
bool kbTouchEntry(int x,int y){ bool d=kbTouch(x,y)==1; if(!d) kbDraw(); return d; }
String kbEntry(){ return entry; }
