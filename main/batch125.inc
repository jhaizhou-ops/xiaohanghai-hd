// 总是一起画、画法也一样的零件排到一块儿，次序表跟着挪：画的时候首尾相接，一批就派完。顶点不动，同一套里的先后也不动
void gather125(vector<Part>& list,uint32_t* order,size_t room){
 auto kind=[](const Part& p){return std::make_tuple(p.canvas34,p.hard124,p.still108,p.clip,p.backed55,p.watch,p.battery,p.shutter,p.pair98>0,p.infill34,p.consignment,p.armor,p.coveredBy,p.id,p.fitPart,p.bits,p.bow);};
 vector<Part> to=list;std::stable_sort(to.begin(),to.end(),[&](const Part& a,const Part& b){return kind(a)<kind(b);});
 vector<uint32_t> out;std::map<std::pair<int,int>,int> had;                    // 有的零件共用同一段，只抄一份
 for(auto& p:to){auto [at,fresh]=had.emplace(std::make_pair(p.start,p.n),int(out.size()));if(fresh)out.insert(out.end(),order+p.start,order+p.start+p.n);p.start=at->second;}
 if(out.size()>room){fprintf(stderr,"零件的次序表有半截重叠的，归不了堆\n");abort();}
 std::copy(out.begin(),out.end(),order);list.swap(to);
}
