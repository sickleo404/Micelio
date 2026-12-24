#pragma once
// The file picker returns absolute Unicode paths. Preserve existing extended
// paths and translate long drive and network paths for the Windows CRT.
constexpr int pathCapacity=32768;
inline wstring diskPath(const wchar_t* name){
 wstring s(name);
 if(s.size()<MAX_PATH||s.rfind(L"\\\\?\\",0)==0||s.rfind(L"\\\\.\\",0)==0)return s;
 if(s.rfind(L"\\\\",0)==0)return L"\\\\?\\UNC\\"+s.substr(2);
 if(s[1]==L':'&&s[2]==L'\\')return L"\\\\?\\"+s;
 return s;
}
inline FILE* openDisk(const wchar_t* name,const wchar_t* mode){
 return _wfopen(diskPath(name).c_str(),mode);
}
#include "patchio.h"
template<class Writer>inline bool atomicFile(const wchar_t* name,Writer writer){
 wstring target=diskPath(name);
 auto dir=target.substr(0,target.find_last_of(L"\\/")+1);
 // A failed write must never truncate the previous preset.
 for(int i=0;i<16;i++){
  auto tmp=diskPath((dir+L".micelio-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount())+L"-"+std::to_wstring(i)+L".tmp").c_str());
  HANDLE f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
  if(f==INVALID_HANDLE_VALUE){if(GetLastError()==ERROR_FILE_EXISTS)continue;return false;}
  DWORD wrote=0;
  bool ok=writer([&](const void* data,DWORD n){return WriteFile(f,data,n,&wrote,nullptr)&&wrote==n;})&&FlushFileBuffers(f);
  ok=CloseHandle(f)&&ok;
  if(ok&&MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
  DeleteFileW(tmp.c_str());return false;
 }
 return false;
}
inline bool saveState(const wchar_t* name,const Model::State& state,SamplePtr sample={},RoomState room={}){
 return atomicFile(name,[&](auto write){return writeBank(state,sample,write,&room);});
}
inline bool readState(const wchar_t* name,Model& m){
 FILE* f=openDisk(name,L"rb");if(!f)return false;
 bool ok=loadBank(m,true,[&](void* data,int n){return int(fread(data,1,n,f));},[&](){return fgetc(f)==EOF&&!ferror(f);});
 return fclose(f)==0&&ok;
}
