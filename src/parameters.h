#pragma once
// Included from model.h, inside namespace mc. IDs below V31 remain unchanged.
enum Channel {BASSBUS, PADBUS, LEADBUS, NATUREBUS, MANUAL, DRONE, ARP, BELL, TEXTURE, EVENTBUS, DRUMS, CHANNELS};
constexpr const wchar_t* buses[]={L"Sub / bass",L"Pad",L"Melody",L"Nature",L"Manual notes",L"Drone",L"Arpeggio",L"Bells",L"Texture",L"FX events",L"Drums"};
constexpr int order[]={DRONE,BASSBUS,PADBUS,LEADBUS,ARP,BELL,TEXTURE,NATUREBUS,EVENTBUS,DRUMS,MANUAL};
enum Target {TRHYTHM,TTEMPO,TTONE,TDELAY,TSPACE,TBASS,TPAD,TLEAD,TNATURE,TDRIFT,TMANUAL,TDRONE,TARP,TBELLS,TTEXTURE,TEVENT,TDRUMS,
 TSHIM,TCHORUS,TFILTER,TTAPE,TCOMP,TLIMIT,TGRAIN,TDITHER,TCRISP,TDENSE,TBRIGHT,TMOVE,TTENSE,TFREEZE,TOXIDE,TWOW,TBLUR,TREVERSE,TRESONATOR,TMICRO,TREAD,TGRAINSIZE,TDIRECTION,DEST};
constexpr int nodeFor(int c){return c<4?5+c:6+c;}
constexpr int busFor(int t){return t>=TBASS&&t<=TNATURE?t-5:t>=TMANUAL&&t<=TDRUMS?t-6:-1;}
constexpr const wchar_t* dest[]={L"Rhythm",L"Tempo",L"Tone",L"Delay",L"Space",buses[0],buses[1],buses[2],buses[3],L"Drift",buses[4],buses[5],buses[6],buses[7],buses[8],buses[9],buses[10],
 L"Shimmer",L"Chorus",L"Filter",L"Tape",L"Compressor",L"Limiter",L"Grains",L"Dither",L"Crisp",L"Density",L"Brightness",L"Motion",L"Tension",
 L"Granular Freeze",L"Tape Decay",L"Wow & Flutter",L"Spectral Blur",L"Reverse Delay",L"Resonator",L"Microloop",L"WAV scan",L"WAV grains",L"WAV direction"};
static_assert(sizeof(dest)/sizeof(dest[0])==DEST);
inline const wchar_t* axisName(int t,int a){
 if(busFor(t)>=0)return a?L"Volume":L"Pan";
 constexpr const wchar_t* sound[][2]={{L"Frequency",L"Depth"},{L"Speed",L"Swing"},{L"Pan",L"Brightness"},{L"Delay",L"Echo"},{L"Width",L"Reverb"}};
 constexpr const wchar_t* post[][2]={{L"Color",L"Mix"},{L"Speed",L"Mix"},{L"Cutoff",L"Mix"},{L"Drive",L"Mix"},{L"Threshold",L"Ratio"},{L"Ceiling",L"Release"},
 {L"Duration",L"Grains"},{L"Bit",L"Dither"},{L"Mix",L"Crisp"},{L"Density",L"Probability"},{L"Cutoff",L"Brightness"},{L"Period",L"Motion"},{L"Tension",L"Drift"},
 {L"Grain",L"Mix"},{L"Tempo",L"Mix"},{L"Speed",L"Mix"},{L"Memory",L"Mix"},{L"Duration",L"Mix"},{L"Frequency",L"Mix"},{L"Duration",L"Mix"},{L"Position",L"Speed"},{L"Grain",L"Pitch"},{L"Reverse",L"Probability"}};
 return t<5?sound[t][a]:t>=TSHIM?post[t-TSHIM][a]:a?L"Pulses":L"Variation";
}
enum ChannelField {POWER,CPAN,MUTED,SOLO,ROUTE,CYCLE,PULSATE,MOD,LOOP_AUDIO,CFIELDS};
constexpr const wchar_t* mixerName[]={L"On",L"Pan",L"Mute",L"Solo",L"FX send",L"Cycle",L"Fade",L"Modulation",L"Audio loop"};
enum {MORE_FX=V31,MIX=MORE_FX+(CHANNELS-5)*STRIDE,VOLUMES=MIX+CHANNELS*CFIELDS,EXT=VOLUMES+CHANNELS-4,PFILTER=EXT+N,PARAM=PFILTER+N};
constexpr int fx(int c,int f){return c<5?FX+c*STRIDE+f:MORE_FX+(c-5)*STRIDE+f;}
constexpr bool fxParam(int i){return (i>=FX&&i<OLD)||(i>=MORE_FX&&i<MIX);}
constexpr int fxChannel(int i){return i<OLD?(i-FX)/STRIDE:5+(i-MORE_FX)/STRIDE;}
constexpr int fxField(int i){return (i<OLD?i-FX:i-MORE_FX)%STRIDE;}
constexpr int ch(int c,int f){return MIX+c*CFIELDS+f;}
constexpr int vol(int c){return c<4?c:VOLUMES+c-4;}
constexpr int ext(int i){return EXT+i;}
constexpr int fBus(int i){return PFILTER+i;}
enum Settings {
 MINORSCALE=PARAM,PROG,PROGTIME,BRIGHT,MOVEMENT,TENSION,LFOSEC,WALK,FADE,
 FIFTH,DETUNE,DRONEFILTER,BASSOCT,BASSLEN,BASSSPARSE,
 VOICING,PADATT,PADREL,PADLIGHT,MELODY,RANGE,NOTES,REST,
 PATTERN,ARPRATE,SEQLEN,ARPFILL,ARPCHANCE,
 RARITY,RING,STEREO,NOISELV,VINYL,TAPENOISE,CLOUDLV,
 RAIN,WIND,SEA,BIRDS,FIRE,NATFREQ,
 EVENTTYPE,EVENTPROB,GAP,SWELLTIME,
 BPM,BEATS,SWING,HUMAN,CHANCE,KICK,RIM,SHAKER,
 VERBTAIL,DELAYTIME,REGEN,SHIM,SHIMTONE,CHORUS,CHRATE,CUTOFF,FILTERMIX,DRIVE,TAPEMIX,THRESH,RATIO,CEILING,RECOVER,V32
};
#include "labparams.h"
struct Detail{const wchar_t* label;float value;int steps=0;};
constexpr Detail detail[]={
 {L"Natural minor",0,1},{L"Progression",0,3},{L"Chord length",.28f},{L"Brightness",.5f},{L"Motion",0},{L"Tension",.5f},{L"LFO period",.22f},{L"Random walk",.38f},{L"Fade-in",.10f},
 {L"Fifth",.56f},{L"Detune",.32f},{L"Filter",.57f},{L"Octave",.5f,2},{L"Duration",.5f},{L"Rarity",0},
 {L"Voicing",0,3},{L"Attack",.5f},{L"Release",.5f},{L"Brightness",.5f},{L"Phrasing",0,1},{L"Range",.5f,4},{L"Note density",.5f},{L"Rests",.64f},
 {L"Pattern",0,3},{L"Speed",.5f,4},{L"Steps",7.f/15,15},{L"Fill",.61f},{L"Probability",.84f},
 {L"Rarity",.57f},{L"Decay",.65f},{L"Random pan",.73f},{L"Noise",.42f},{L"Vinyl",.32f},{L"Tape",.22f},{L"Grains",.27f},
 {L"Rain",0},{L"Wind",0},{L"Sea",0},{L"Birds",0},{L"Fire",0},{L"Frequency",.42f},
 {L"Event",0,3},{L"Probability",.52f},{L"Min. interval",.23f},{L"Duration",.36f},
 {L"BPM",.25f,140},{L"Beat density",.41f},{L"Swing",.18f},{L"Humanize",.23f},{L"Probability",.84f},{L"Kick",.73f},{L"Rim",.43f},{L"Shaker",.39f},
 {L"Tail",.5f},{L"Tempo",.5f},{L"Feedback",.5f},{L"Shimmer",0},{L"Color",.61f},{L"Chorus",0},{L"Speed",.28f},{L"Cutoff",.58f},{L"Filter",0},{L"Drive",.44f},{L"Tape",0},{L"Threshold",.48f},{L"Compression",0},{L"Ceiling",1},{L"Release",.42f}
};
static_assert(sizeof(detail)/sizeof(*detail)==V32-PARAM);
constexpr const wchar_t* progressions[]={L"Fixed",L"Circular",L"Descending",L"Suspended"};
constexpr const wchar_t* voicings[]={L"Original",L"Close",L"Open",L"Inverted"};
constexpr const wchar_t* phrases[]={L"Original",L"Motifs"};
constexpr const wchar_t* patterns[]={L"Ascending",L"Descending",L"Up and down",L"Random"};
constexpr const wchar_t* speeds[]={L"¼",L"½",L"1×",L"2×",L"4×"};
constexpr const wchar_t* eventsFX[]={L"Alternating",L"Swell",L"Riser",L"Reverse"};
constexpr const wchar_t* octaves[]={L"−1",L"Base",L"+1"};
inline const wchar_t* const* options(int id){
 if(id>=V32&&id<LAB_NODES&&labEffect(id)==RESONATOR&&labField(id)==L_C)return materials;
 switch(id){case PROG:return progressions;case VOICING:return voicings;case MELODY:return phrases;case PATTERN:return patterns;case ARPRATE:return speeds;case EVENTTYPE:return eventsFX;case BASSOCT:return octaves;default:return nullptr;}
}
inline float mappedSeconds(int i,float x){
 if(i==PROGTIME)return 8+82*x;
 if(i==LFOSEC)return 10+230*x;
 if(i==GAP)return 3+87*x;
 if(i==SWELLTIME)return .7f+5.3f*x;
 if(i==RING)return .32f+7.68f*x;
 if(i==FADE)return .03f+4.97f*x;
 return 7+30*x;
}
