#pragma once
// The low 32 bits store a turn. High bits store radius, routing and motion.
// Audio advances only the angle, using CAS so a concurrent drag always wins.
struct Orbit {
 uint32_t phase=0;
 int radius=60,source=CHANNELS,period=32;
 bool spin=false,reverse=false;
 float angle()const{return phase*(tau/4294967296.f);}
 uint64_t pack()const{
  return phase|(uint64_t(radius)<<32)|(uint64_t(source)<<40)|(uint64_t(period)<<44)|
         (uint64_t(spin)<<52)|(uint64_t(reverse)<<53);
 }
 static Orbit unpack(uint64_t a){
  return {uint32_t(a),int(a>>32&255),int(a>>40&15),int(a>>44&255),bool(a>>52&1),bool(a>>53&1)};
 }
 static Orbit initial(int i){
  return {uint32_t((uint64_t(i)*7+9)%10*4294967296ull/10),
          32+(i*29)%65,CHANNELS,24+i*4,i==0||i==2,bool(i%2)};
 }
};
struct RoomState {
 // The second word was a 0/1 visited flag in 4.2 and 4.3.1.
 enum : uint32_t { Visited=1, NodesOnly=2 };
 uint32_t enabled=0,flags=0;
 uint64_t node[N]{};
 bool valid()const{
  if(enabled>1||(flags&~(Visited|NodesOnly)))return false;
  for(auto a:node){
   Orbit o=Orbit::unpack(a);
   if(o.pack()!=a||o.radius>100||o.source>CHANNELS||o.period<4||o.period>180)return false;
  }
  return true;
 }
};
struct Spatial {
 std::atomic<uint64_t> node[N]{};
 std::atomic<bool> enabled{false},visited{false},baseSound{true};
 std::atomic<int> held{-1};
 Orbit get(int i)const{return Orbit::unpack(node[i]);}
 void reset(){baseSound=true;enabled=false;visited=false;for(int i=0;i<N;i++)node[i]=Orbit::initial(i).pack();}
 RoomState save()const{
  RoomState r;r.enabled=enabled;r.flags=(visited?RoomState::Visited:0u)|(baseSound?0u:RoomState::NodesOnly);
  for(int i=0;i<N;i++)r.node[i]=node[i];
  return r;
 }
 void load(const RoomState& r){
  for(int i=0;i<N;i++)node[i]=r.node[i];
  visited=bool(r.flags&RoomState::Visited);enabled=bool(r.enabled);
  baseSound=!(r.flags&RoomState::NodesOnly);
 }
};
