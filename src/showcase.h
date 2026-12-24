#pragma once
#include "model.h"
namespace mc {
// Both sounds use the same path as an edited, saved user preset.
inline void showcase(Model& m,bool sea){
 m.load(sea?2:1);m.p[ECO]=(sea?WATER:FLOOR)/7.f;m.p[AMOUNT]=sea?.82f:.86f;
 m.p[KEY]=(sea?2:5)/11.f;m.p[SCALE]=.4f;m.p[MINORSCALE]=sea;
 m.p[SEED]=(sea?5017:1730)/9998.f;m.p[GAIN]=.70f;
 m.p[PROG]=sea?2.f/3:1;m.p[PROGTIME]=sea?.08f:.13f;
 m.p[VOICING]=2.f/3;m.p[MELODY]=1;m.p[REST]=sea?.72f:.54f;
 m.p[RATE]=sea?.55f:.46f;m.p[MOVEMENT]=sea?.29f:.56f;
 m.p[LFOSEC]=.084f;m.p[FADE]=.19f;m.p[BRIGHT]=sea?.44f:.57f;
 m.p[TENSION]=sea?.58f:.36f;m.p[BASSLEN]=.72f;m.p[BASSSPARSE]=.28f;
 m.p[ROOM]=sea?.66f:.82f;m.p[VERBTAIL]=.54f;m.p[SHIM]=sea?.13f:.29f;
 m.p[CHORUS]=.33f;m.p[TAPEMIX]=.23f;m.p[RATIO]=.4f;m.p[THRESH]=.41f;
 m.p[CEILING]=.82f;m.p[FLOW]=.18f;m.p[MUTATION]=.27f;m.p[RADIUS]=.35f;
 m.p[RAIN]=sea?.18f:.12f;m.p[WIND]=.32f;m.p[BIRDS]=sea?0:.26f;m.p[SEA]=sea?.71f:0;
 m.p[EVENTTYPE]=sea?1:1.f/3;m.p[GAP]=.09f;m.p[EVENTPROB]=.86f;
 m.p[BPM]=(sea?36:24)/140.f;m.p[ARPRATE]=.25f;m.p[ARPFILL]=.56f;
 m.p[SEQLEN]=10.f/15;m.p[PATTERN]=2.f/3;m.p[ARPCHANCE]=.74f;
 m.p[BEATS]=.33f;m.p[SWING]=.22f;m.p[HUMAN]=.47f;
 m.p[VINYL]=.048f;m.p[CLOUDLV]=.64f;m.p[NOISELV]=.27f;
 for(int c=0;c<CHANNELS;c++){
  const float a[]={.57f,.72f,.55f,.39f,.8f,.41f,.59f,.42f,.34f,.23f,.40f};
  const float b[]={.71f,.49f,.31f,.59f,.8f,.29f,.30f,.39f,.3f,.54f,.56f};
  m.p[ch(c,POWER)]=c!=DRUMS||sea;
  m.p[vol(c)]=sea?b[c]:a[c];m.p[ch(c,ROUTE)]=c==DRUMS?.24f:c==BASSBUS?.45f:.81f;
 }
 for(int c:{DRONE,BELL,ARP,TEXTURE})m.p[ch(c,PULSATE)]=c==ARP?.47f:.66f;
 m.p[ch(sea?DRUMS:ARP,LOOP_AUDIO)]=1;m.p[ch(TEXTURE,LOOP_AUDIO)]=1;
 m.p[ch(ARP,CYCLE)]=10.f/30;m.p[ch(TEXTURE,CYCLE)]=24.f/30;
 m.p[ch(DRUMS,CYCLE)]=16.f/30;
 m.recipe(BELL,2);m.p[fx(BELL,BLEND)]=.36f;
 m.recipe(LEADBUS,0);m.p[fx(LEADBUS,BLEND)]=.49f;
 m.assign(0,sea?TDRUMS:TBELLS);m.setPoint(0,{119,119});
 m.assign(1,sea?TNATURE:TPAD);m.setPoint(1,{212,44});
 m.assign(2,TDRONE);m.setPoint(2,{261,175});
 m.setPoint(3,{339,79});m.setPoint(4,{453,122});
 m.add(-1,{359,208});m.assign(5,TSHIM);
 m.add(-1,{189,219});m.assign(6,TGRAIN,LEADBUS);
 m.add(-1,{270,72});m.assign(7,sea?TEVENT:TARP);
 m.policy[edge(2,5)]=LOCKED;
}
}
