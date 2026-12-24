#pragma once
// Preserve legacy state sizes. Only a tagged bank with a recording has a
// length-prefixed WAV payload, in both .micelio files and VST3 streams.
template<class Write>inline bool writeBank(Model::State state,SamplePtr sample,Write write,const RoomState* room=nullptr){
 if(sample)state.tag=0x4143494d;
 bool spatial=room&&room->visited;
 if(spatial)state.tag=sample?0x4343494d:0x4243494d;
 if(!write(&state,sizeof state)||(spatial&&!write(room,sizeof *room)))return false;
 if(!sample)return true;
 uint32_t size=uint32_t(sample->original.size());
 return write(&size,4)&&write(sample->original.data(),size);
}
template<class Read,class Done>inline bool loadBank(Model& model,bool keep,Read read,Done done){
 Model::State state{};
 int bytes=read(&state,sizeof state);if(bytes<8)return false;
 SamplePtr sample;
 RoomState room{};
 bool spatial=state.tag==0x4243494d||state.tag==0x4343494d;
 if(spatial){
  if(bytes!=sizeof state||read(&room,sizeof room)!=sizeof room||!room.valid())return false;
  state.tag=state.tag==0x4343494d?0x4143494d:0x3943494d;
 }
 if(state.tag==0x4143494d){
  uint32_t size=0;
  if(bytes!=sizeof state||read(&size,4)!=4||size<44||size>wavMax)return false;
  std::vector<unsigned char> data(size);
  if(read(data.data(),size)!=int(size))return false;
  sample=decodeWave(std::move(data));if(!sample)return false;
  state.tag=0x3943494d;
 }
 if(!done()||!model.restore(state,bytes,keep))return false;
 if(spatial)model.spatial.load(room);else model.spatial.reset();
 model.publish(std::move(sample));return true;
}
