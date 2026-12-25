#include "screens.h"
#include "display.h"
#include <Arduino_GFX_Library.h>
static const uint16_t BG=0x10A2, INK=0xFFFF, DIM=0xAD75, DARK=0x2104;
static const uint16_t ORANGE=0xFD20, CREAM=0xFFDA, TAN=0xD69A, STICKY=0xFFE0;

void drawPet(int cx,int cy,int u,bool blink,uint16_t body){
  Arduino_GFX* g=gfx(); if(!g) return;
  auto px=[&](int dx,int dy,int w,int h,uint16_t c){
    g->fillRect(cx+dx*u,cy+dy*u,w*u,h*u,c); };
  px(-4,-6,2,2,body); px(2,-6,2,2,body);
  px(-5,-4,10,8,body); px(-3,0,6,4,CREAM);
  if(blink){ px(-3,-2,2,1,DARK); px(1,-2,2,1,DARK); }
  else { px(-3,-3,2,2,DARK); px(1,-3,2,2,DARK); }
  px(-1,1,2,1,DARK); px(-4,4,8,3,body);
}
static const uint16_t PALETTE[]={0xFD20,0xFBE0,0x07E0,0x3D7F,0xF81F,0xFFFF};
uint16_t spriteColor(int idx){ return PALETTE[((idx%6)+6)%6]; }
void drawPetEx(int cx,int cy,int u,bool blink,int color,int ears,int acc){
  Arduino_GFX* g=gfx(); if(!g) return;
  uint16_t body=spriteColor(color);
  auto px=[&](int dx,int dy,int w,int h,uint16_t c){
    g->fillRect(cx+dx*u,cy+dy*u,w*u,h*u,c); };
  if(ears==0){ px(-4,-6,2,2,body); px(2,-6,2,2,body); }        // pointy
  else if(ears==1){ px(-6,-4,2,5,body); px(4,-4,2,5,body); }   // floppy
  else { px(-1,-7,2,3,body); }                                  // sprout
  px(-5,-4,10,8,body); px(-3,0,6,4,CREAM);
  if(blink){ px(-3,-2,2,1,DARK); px(1,-2,2,1,DARK); }
  else { px(-3,-3,2,2,DARK); px(1,-3,2,2,DARK); }
  px(-1,1,2,1,DARK); px(-4,4,8,3,body);
  if(acc==1){ px(-1,-8,2,2,0xF800); px(-3,-7,2,1,0xF800); px(1,-7,2,1,0xF800); } // bow
  else if(acc==2){ px(-4,-8,8,2,0x2945); px(-3,-10,6,2,0x2945); }               // hat
  else if(acc==3){ px(-4,-3,3,1,DARK); px(1,-3,3,1,DARK); px(-1,-3,2,1,DARK); } // glasses
}
static int wrap(Arduino_GFX* g,String t,int x,int y,int chars,int lh){
  while(t.length()){
    String chunk=t;
    if((int)t.length()>chars){
      int cut=t.lastIndexOf(' ',chars);
      if(cut<8) cut=chars;
      chunk=t.substring(0,cut); t=t.substring(cut+1);
    } else t="";
    g->setCursor(x,y); g->print(chunk); y+=lh;
  }
  return y;
}
void drawEncounter(const PetState& s,const Encounter& e){
  Arduino_GFX* g=gfx(); if(!g) return;
  g->fillScreen(BG);
  g->setTextColor(DIM); g->setTextSize(2);
  wrap(g,e.scene.length()?e.scene:"A wild encounter!",30,18,36,22);
  drawPet(95,150,8,false,ORANGE);
  drawPet(385,150,8,false,TAN);
  g->setTextColor(INK); g->setTextSize(2);
  g->setCursor(55,225); g->print(e.a.length()?e.a:s.name);
  g->setCursor(345,225); g->print(e.b.length()?e.b:"???");
  int start=max(0,e.count-4), y=258;
  for(int i=start;i<e.count;i++){
    bool mine=e.lines[i].speaker==s.name;
    int x=mine?30:150;
    g->fillRoundRect(x,y,300,44,10,mine?0x2945:0x4208);
    g->setTextColor(INK); g->setTextSize(2);
    wrap(g,e.lines[i].speaker+": "+e.lines[i].line,x+12,y+8,24,20);
    y+=50;
  }
  g->setTextColor(DIM); g->setCursor(150,462); g->print("tap to close");
}
void drawNotes(const PetState& s,const Note* notes,int count){
  Arduino_GFX* g=gfx(); if(!g) return;
  g->fillScreen(BG);
  g->setTextColor(INK); g->setTextSize(3);
  g->setCursor(30,24); g->printf("Notes for %s (%d)",s.name.c_str(),count);
  if(count==0){
    drawPet(240,220,12,false,ORANGE);
    g->setTextSize(2); g->setTextColor(DIM);
    g->setCursor(140,360); g->print("no notes yet. tap to close");
    return;
  }
  g->fillRoundRect(55,80,370,300,8,STICKY);
  g->fillRect(55,80,370,34,0xFDE0);
  g->setTextColor(DARK); g->setTextSize(2);
  g->setCursor(75,90); g->printf("from %s",notes[0].from.c_str());
  g->setTextSize(3);
  wrap(g,notes[0].text,80,145,20,34);
  g->setTextColor(DIM); g->setTextSize(2);
  g->setCursor(95,420); g->print("tap = mark read + close");
}

void drawStats(const PetState& s,const Friend* f,int count){
  Arduino_GFX* g=gfx(); if(!g) return;
  g->fillScreen(BG); drawPet(80,95,7,false,ORANGE);
  g->setTextColor(INK); g->setTextSize(3);
  g->setCursor(150,45); g->printf("%s Lv.%d",s.name.c_str(),s.level);
  g->setTextSize(2); g->setTextColor(DIM);
  g->setCursor(150,85); g->printf("mood %d/5   energy %d/5",s.mood,s.energy);
  g->setCursor(150,112); g->printf("notes waiting: %d",s.notes);
  g->setTextColor(INK); g->setCursor(30,165); g->print("memories:");
  g->setTextColor(DIM); int y=192;
  if(!s.memoryCount){ g->setCursor(30,y); g->print("- none yet"); y+=24; }
  for(int i=0;i<s.memoryCount;i++){ y=wrap(g,"- "+s.memories[i],30,y,36,22)+4; }
  g->setTextColor(INK); g->setCursor(30,268); g->print("friends (tap = message):");
  y=300;  // fixed rows so touch zones match
  for(int i=0;i<count && y<440;i++){
    if(f[i].name==s.name) continue;
    g->fillRoundRect(30,y,420,38,8,0x2945);
    g->setTextColor(INK); g->setCursor(45,y+10);
    g->printf("%s (%s) Lv.%d mood %d",f[i].name.c_str(),
              f[i].owner.c_str(),f[i].level,f[i].mood);
    y+=46;
  }
  g->setTextColor(DIM); g->setCursor(150,462); g->print("tap top = close");
}
void drawMessage(const PetState& s,const String& to,const char* phrase,bool sent){
  Arduino_GFX* g=gfx(); if(!g) return;
  g->fillScreen(BG);
  g->setTextColor(INK); g->setTextSize(3);
  g->setCursor(30,30); g->printf("Note to %s",to.c_str());
  g->fillRoundRect(45,95,390,190,10,STICKY);
  g->setTextColor(DARK); g->setTextSize(3);
  wrap(g,phrase,70,130,20,36);
  g->setTextSize(2);
  if(sent){ g->setTextColor(0x07E0); g->setCursor(165,320); g->print("sent! tap to close"); }
  else {
    g->fillRoundRect(30,320,130,64,10,0x2945);
    g->fillRoundRect(175,320,130,64,10,0x2945);
    g->fillRoundRect(320,320,130,64,10,0x07E0);
    g->setTextColor(INK); g->setCursor(62,342); g->print("next");
    g->setCursor(215,342); g->print("type");
    g->setCursor(360,342); g->print("SEND");
    g->setTextColor(DIM); g->setCursor(165,430); g->print("tap top = cancel");
  }
}
void drawQuiet(const PetState& s){
  Arduino_GFX* g=gfx(); if(!g) return;
  g->fillScreen(0x0000);
  g->setTextColor(DIM); g->setTextSize(5);
  g->setCursor(130,60); g->print(s.timeStr);
  drawPet(240,250,14,true,0x9A60);
  g->setTextSize(2); g->setCursor(120,390);
  g->printf("%s is resting. tap to wake",s.name.c_str());
}
