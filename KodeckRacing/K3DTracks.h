#pragma once
namespace K3Tracks {
constexpr int Count=5;
inline const char* name(int id){static const char* names[]={"COASTLINE","DESERT RUN","NIGHT CITY","ALPINE PASS","REDWOOD RUN"};return names[id>=0&&id<Count?id:0];}
inline const char* shortName(int id){static const char* names[]={"COAST","DESERT","NIGHT","ALPINE","REDWOOD"};return names[id>=0&&id<Count?id:0];}
inline const char* recordKey(int id){static const char* keys[]={"r4best0","r4best1","r4best2","r4best3","r4best4"};return keys[id>=0&&id<Count?id:0];}
}
