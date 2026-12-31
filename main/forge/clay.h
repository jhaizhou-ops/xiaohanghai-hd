// 捏泥：一串有粗细的点连成的泥条，挨着的融成一体。距离场抽成网格（surface nets），花纹直接压在面上。
#pragma once
#include "plan.h"
namespace forge {
struct ClayPoint{float x,y,z,nx,ny,nz,open;};struct ClayMesh{std::vector<ClayPoint> points;std::vector<uint32_t> index;};
using Batch=std::vector<const Clay*>;
std::vector<Batch> together(const std::vector<Clay>&);                     // 同料同花纹、挨上了的归成一团，一起捏，接缝就没了
ClayMesh knead(const Batch&,float metre,float fine=1);                     // 输出是船身单位
}
