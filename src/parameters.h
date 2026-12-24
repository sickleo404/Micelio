#pragma once
// Included from model.h, inside namespace mc. IDs below V31 remain unchanged.
enum Channel {BASSBUS, PADBUS, LEADBUS, NATUREBUS, MANUAL, DRONE, ARP, BELL, TEXTURE, EVENTBUS, DRUMS, CHANNELS};
constexpr const wchar_t* buses[]={L"Sub / basso",L"Pad",L"Melodia",L"Natura",L"Note manuali",L"Drone",L"Arpeggio",L"Campane",L"Texture",L"Eventi FX",L"Batteria"};
constexpr int order[]={DRONE,BASSBUS,PADBUS,LEADBUS,ARP,BELL,TEXTURE,NATUREBUS,EVENTBUS,DRUMS,MANUAL};
enum Target {TRHYTHM,TTEMPO,TTONE,TDELAY,TSPACE,TBASS,TPAD,TLEAD,TNATURE,TDRIFT,TMANUAL,TDRONE,TARP,TBELLS,TTEXTURE,TEVENT,TDRUMS,
 TSHIM,TCHORUS,TFILTER,TTAPE,TCOMP,TLIMIT,TGRAIN,TDITHER,TCRISP,TDENSE,TBRIGHT,TMOVE,TTENSE,TFREEZE,TOXIDE,TWOW,TBLUR,TREVERSE,TRESONATOR,TMICRO,TREAD,TGRAINSIZE,TDIRECTION,DEST};
constexpr int nodeFor(int c){return c<4?5+c:6+c;}
constexpr int busFor(int t){return t>=TBASS&&t<=TNATURE?t-5:t>=TMANUAL&&t<=TDRUMS?t-6:-1;}
constexpr const wchar_t* dest[]={L"Ritmo",L"Tempo",L"Tono",L"Delay",L"Spazio",buses[0],buses[1],buses[2],buses[3],L"Deriva",buses[4],buses[5],buses[6],buses[7],buses[8],buses[9],buses[10],
 L"Shimmer",L"Chorus",L"Filtro",L"Nastro",L"Compressore",L"Limiter",L"Grani",L"Dither",L"Crisp",L"Densità",L"Luminosità",L"Movimento",L"Tensione",
 L"Granular Freeze",L"Tape Decay",L"Wow & Flutter",L"Spectral Blur",L"Reverse Delay",L"Resonator",L"Microloop",L"Lettura WAV",L"Grani WAV",L"Verso WAV"};
static_assert(sizeof(dest)/sizeof(dest[0])==DEST);
inline const wchar_t* axisName(int t,int a){
 if(busFor(t)>=0)return a?L"Volume":L"Pan";
 constexpr const wchar_t* sound[][2]={{L"Frequenza",L"Profondità"},{L"Velocità",L"Oscillazione"},{L"Pan",L"Luminosità"},{L"Ritardo",L"Eco"},{L"Ampiezza",L"Riverbero"}};
 constexpr const wchar_t* post[][2]={{L"Colore",L"Mix"},{L"Velocità",L"Mix"},{L"Taglio",L"Mix"},{L"Spinta",L"Mix"},{L"Soglia",L"Rapporto"},{L"Tetto",L"Rilascio"},
 {L"Durata",L"Grani"},{L"Bit",L"Dither"},{L"Mix",L"Crisp"},{L"Densità",L"Probabilità"},{L"Taglio",L"Luminosità"},{L"Periodo",L"Movimento"},{L"Tensione",L"Deriva"},
 {L"Grano",L"Mix"},{L"Tempo",L"Mix"},{L"Velocità",L"Mix"},{L"Memoria",L"Mix"},{L"Durata",L"Mix"},{L"Frequenza",L"Mix"},{L"Durata",L"Mix"},{L"Posizione",L"Velocità"},{L"Grano",L"Intonazione"},{L"Inverso",L"Probabilità"}};
 return t<5?sound[t][a]:t>=TSHIM?post[t-TSHIM][a]:a?L"Impulsi":L"Variazione";
}
enum ChannelField {POWER,CPAN,MUTED,SOLO,ROUTE,CYCLE,PULSATE,MOD,LOOP_AUDIO,CFIELDS};
constexpr const wchar_t* mixerName[]={L"Attivo",L"Pan",L"Muto",L"Solo",L"Invio FX",L"Ciclo",L"Dissolvenza",L"Modulazione",L"Loop audio"};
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
 {L"Minore naturale",0,1},{L"Progressione",0,3},{L"Durata accordo",.28f},{L"Luminosità",.5f},{L"Movimento",0},{L"Tensione",.5f},{L"Periodo LFO",.22f},{L"Deriva casuale",.38f},{L"Entrata",.10f},
 {L"Quinta",.56f},{L"Detune",.32f},{L"Filtro",.57f},{L"Ottava",.5f,2},{L"Durata",.5f},{L"Rarità",0},
 {L"Voicing",0,3},{L"Attacco",.5f},{L"Rilascio",.5f},{L"Brillantezza",.5f},{L"Fraseggio",0,1},{L"Estensione",.5f,4},{L"Densità note",.5f},{L"Pause",.64f},
 {L"Pattern",0,3},{L"Velocità",.5f,4},{L"Passi",7.f/15,15},{L"Riempimento",.61f},{L"Probabilità",.84f},
 {L"Rarità",.57f},{L"Decadimento",.65f},{L"Pan casuale",.73f},{L"Rumore",.42f},{L"Vinile",.32f},{L"Nastro",.22f},{L"Grani",.27f},
 {L"Pioggia",0},{L"Vento",0},{L"Mare",0},{L"Uccelli",0},{L"Fuoco",0},{L"Frequenza",.42f},
 {L"Evento",0,3},{L"Probabilità",.52f},{L"Intervallo min.",.23f},{L"Durata",.36f},
 {L"BPM",.25f,140},{L"Densità ritmica",.41f},{L"Swing",.18f},{L"Umanizza",.23f},{L"Probabilità",.84f},{L"Kick",.73f},{L"Rim",.43f},{L"Shaker",.39f},
 {L"Coda",.5f},{L"Tempo",.5f},{L"Feedback",.5f},{L"Shimmer",0},{L"Colore",.61f},{L"Chorus",0},{L"Velocità",.28f},{L"Taglio",.58f},{L"Filtro",0},{L"Spinta",.44f},{L"Nastro",0},{L"Soglia",.48f},{L"Compressione",0},{L"Tetto",1},{L"Rilascio",.42f}
};
static_assert(sizeof(detail)/sizeof(*detail)==V32-PARAM);
constexpr const wchar_t* progressions[]={L"Fissa",L"Circolare",L"Discendente",L"Sospesa"};
constexpr const wchar_t* voicings[]={L"Originale",L"Stretto",L"Aperto",L"Rivolto"};
constexpr const wchar_t* phrases[]={L"Originale",L"Motivi"};
constexpr const wchar_t* patterns[]={L"Ascendente",L"Discendente",L"Su e giù",L"Casuale"};
constexpr const wchar_t* speeds[]={L"¼",L"½",L"1×",L"2×",L"4×"};
constexpr const wchar_t* eventsFX[]={L"Alternati",L"Swell",L"Riser",L"Reverse"};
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
