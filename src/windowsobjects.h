#pragma once
// Runs entirely on the MTA audio thread. No system spatial settings are changed.
struct WindowsObjects {
 HANDLE event=CreateEventW(nullptr,FALSE,FALSE,nullptr);
 ComHandle<IMMDeviceEnumerator> devices;
 ComHandle<IMMDevice> device;
 ComHandle<ISpatialAudioClient> client;
 ComHandle<ISpatialAudioObjectRenderStream> stream;
 ComHandle<ISpatialAudioObject> objects[N+2];
 ObjectMix mix;
 UINT32 capacity=0;
 bool playing=false;
 ~WindowsObjects(){
  if(playing)stream->Stop();
  for(auto& obj:objects)if(obj.p){obj.p->Release();obj.p=nullptr;}
  if(stream.p){stream.p->Release();stream.p=nullptr;}
  if(event)CloseHandle(event);
 }
 bool open(){
  if(!event||FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&devices.p)))||
     FAILED(devices->GetDefaultAudioEndpoint(eRender,eMultimedia,&device.p))||
     FAILED(device->Activate(__uuidof(ISpatialAudioClient),CLSCTX_ALL,nullptr,(void**)&client.p))||
     FAILED(client->GetMaxDynamicObjectCount(&capacity))||!capacity)return false;
  capacity=min(capacity,UINT32(N));
  WAVEFORMATEX fmt{WAVE_FORMAT_IEEE_FLOAT,1,48000,192000,4,32,0};
  if(client->IsAudioObjectFormatSupported(&fmt)!=S_OK)return false;
  SpatialAudioObjectRenderStreamActivationParams params{};
  params.ObjectFormat=&fmt;params.EventHandle=event;params.Category=AudioCategory_Media;
  params.StaticObjectTypeMask=AudioObjectType(AudioObjectType_FrontLeft|AudioObjectType_FrontRight);
  params.MaxDynamicObjectCount=capacity;params.MinDynamicObjectCount=1;
  PROPVARIANT value{};value.vt=VT_BLOB;value.blob.cbSize=sizeof(params);
  value.blob.pBlobData=reinterpret_cast<BYTE*>(&params);
  if(FAILED(client->ActivateSpatialAudioStream(&value,__uuidof(ISpatialAudioObjectRenderStream),(void**)&stream.p)))return false;
  playing=SUCCEEDED(stream->Start());return playing;
 }
 bool buffer(int i,AudioObjectType type,UINT32 frames,float*& dst){
  auto& obj=objects[i];
  if(!obj.p&&FAILED(stream->ActivateSpatialAudioObject(type,&obj.p)))return false;
  BYTE* bytes=nullptr;UINT32 size=0;
  if(FAILED(obj->GetBuffer(&bytes,&size))||!bytes||size/4<frames)return false;
  dst=reinterpret_cast<float*>(bytes);memset(bytes,0,size);return true;
 }
 bool begin(Model& m,UINT32 frames,UINT32 available,int& count){
  if(!buffer(N,AudioObjectType_FrontLeft,frames,mix.bedL)||
     !buffer(N+1,AudioObjectType_FrontRight,frames,mix.bedR))return false;
  count=0;
  for(int i=0;i<N;i++){
   auto& obj=objects[i];mix.buffers[i]=nullptr;
   if(obj.p){
    BOOL valid=FALSE;
    if(FAILED(obj->IsActive(&valid)))return false;
    if(!valid||!m.spatial.enabled||!m.used(i)){
     if(valid)obj->SetEndOfStream(0);
     obj.p->Release();obj.p=nullptr;
    }
   }
   if(!obj.p&&(!available||!m.spatial.enabled||!m.used(i)))continue;
   bool fresh=!obj.p;
   if(!buffer(i,AudioObjectType_Dynamic,frames,mix.buffers[i]))return false;
   if(fresh)--available;
   ++count;
  }
  mix.configure(m,48000);
  for(int i=0;i<N;i++)if(mix.buffers[i]&&FAILED(objects[i]->SetPosition(mix.x[i],0,mix.z[i])))return false;
  return true;
 }
};
