#pragma once
// 97 座炮台立进领航的那片海，给不开画面的程序用：烘航线、量航道、检查。游戏里由 raiseBatteries104 立，还分开港没开港
#include "pilot.hpp"
namespace passage{
inline void raiseWalls(Ocean &sea,const char *file){
    ifstream f(file);string line,name;int id;vector<Ocean::Wall> all;getline(f,line);
    while(getline(f,line)){stringstream s(line);V at,out;if(s>>id>>name>>at.x>>at.y>>out.x>>out.y&&id==int(all.size()))all.push_back({sea.ports[id].road+at,out,true});}
    if(all.size()!=97)throw runtime_error("battery table");
    sea.wall(std::move(all));
}
}
