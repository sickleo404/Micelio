#pragma once
// Preserve legacy state sizes. Only a tagged bank with a recording has a
// length-prefixed WAV payload, in both .micelio files and VST3 streams.
template<class Write>inline bool writeBank(Model::State state,SamplePtr sample,Write write){
 if(sample)state.tag=0x4143494d;
 if(!write(&state,sizeof state))return false;
 if(!sample)return true;
 uint32_t size=uint32_t(sample->original.size());
 return write(&size,4)&&write(sample->original.data(),size);
}
template<class Read,class Done>inline bool loadBank(Model& model,bool keep,Read read,Done done){
 Model::State state{};
 int bytes=read(&state,sizeof state);if(bytes<8)return false;
 SamplePtr sample;
 if(state.tag==0x4143494d){
  uint32_t size=0;
  if(bytes!=sizeof state||read(&size,4)!=4||size<44||size>wavMax)return false;
  std::vector<unsigned char> data(size);
  if(read(data.data(),size)!=int(size))return false;
  sample=decodeWave(std::move(data));if(!sample)return false;
  state.tag=0x3943494d;
 }
 if(!done()||!model.restore(state,bytes,keep))return false;
 model.publish(std::move(sample));return true;
}
