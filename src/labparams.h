#pragma once
// Included from parameters.h. Never renumber 3.2 host automation IDs.
enum LabEffect {FREEZE,OXIDE,WOW,BLUR,REVERSE,RESONATOR,MICRO,LAB_COUNT};
enum LabControl {L_ON,L_MIX,L_A,L_B,L_C,L_FIELDS};
constexpr int LAB_WIDTH=LAB_COUNT*L_FIELDS+1,LAB_NODES=V32+LAB_WIDTH*CHANNELS,V35=LAB_NODES+N;
constexpr int lab(int c,int e,int f=0){return V32+c*LAB_WIDTH+e*L_FIELDS+f;}
constexpr int chain(int c){return lab(c,LAB_COUNT);}
constexpr int labTarget(int i){return LAB_NODES+i;}
constexpr int labChannel(int id){return (id-V32)/LAB_WIDTH;}
constexpr int labEffect(int id){return ((id-V32)%LAB_WIDTH)/L_FIELDS;}
constexpr int labField(int id){return ((id-V32)%LAB_WIDTH)%L_FIELDS;}
constexpr const wchar_t* materials[]={L"Legno",L"Pietra",L"Vetro",L"Metallo"};
struct LabSpec {
 const wchar_t* labels[3];
 float mix,a,b,c;
};
constexpr LabSpec spec[]={
 {{L"Grano",L"Dispersione",L"Deriva"},.82f,.46f,.58f,.26f},
 {{L"Tempo",L"Usura",L"Perdite"},.64f,.30f,.78f,.36f},
 {{L"Velocità",L"Wow",L"Flutter"},.75f,.36f,.25f,.19f},
 {{L"Memoria",L"Diffusione",L"Fase"},.64f,.38f,.46f,.68f},
 {{L"Durata",L"Feedback",L"Smorzamento"},.43f,.52f,.50f,.46f},
 {{L"Frequenza",L"Rilascio",L"Materiale"},.44f,.38f,.50f,0},
 {{L"Durata",L"Mutazione",L"Ricambio"},.68f,.40f,.42f,.27f}
};
static_assert(LAB_COUNT==TREAD-TFREEZE&&sizeof(spec)/sizeof(*spec)==LAB_COUNT);
inline const wchar_t* labLabel(int e,int f){
 return f==L_ON?L"Attivo":f==L_MIX?L"Mix":spec[e].labels[f-L_A];
}
inline float labDefault(int e,int f){
 const auto& d=spec[e];const float vals[]={0,d.mix,d.a,d.b,d.c};return vals[f];
}
inline float labUnits(int e,float x){
 switch(e){
  case FREEZE:return 24+216*x;
  case OXIDE:return 5+145*x;
  case WOW:return .12f+1.53f*x;
  case BLUR:return .08f+4.42f*x;
  case REVERSE:return 90+790*x;
  case RESONATOR:return 72+1320*x*x;
  default:return 32+568*x;
 }
}
inline const wchar_t* labUnit(int e){
 if(e==OXIDE||e==BLUR)return L" s";
 if(e==WOW||e==RESONATOR)return L" Hz";
 return L" ms";
}
using LabOrder=std::array<int,LAB_COUNT>;
constexpr int perm[]={1,1,2,6,24,120,720,5040};
// A single bounded ID addresses each permutation. Even automation changes
// made by an external host cannot put a processor in two slots at once.
inline LabOrder decodeOrder(int code){
 LabOrder pool={0,1,2,3,4,5,6},out{};
 for(int i=0;i<LAB_COUNT;i++){
  int f=perm[LAB_COUNT-1-i],n=code/f;code%=f;
  out[i]=pool[n];for(int j=n;j<LAB_COUNT-i-1;j++)pool[j]=pool[j+1];
 }
 return out;
}
inline int encodeOrder(const LabOrder& list){
 int code=0;
 for(int i=0;i<LAB_COUNT;i++)for(int j=i+1;j<LAB_COUNT;j++)if(list[j]<list[i])code+=perm[LAB_COUNT-1-i];
 return code;
}
