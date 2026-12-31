WreckMesh &sectionMesh(int lod,bool rough,int k,const Params &v){
 auto &fallen=wrecks97[k].cut[rough];
 if(fallen.points)return fallen;
 double start=CACurrentMediaTime();
 auto &w=fight->wreck[k];
 const auto source=(const Tear::Vertex*)hullMesh[lod].contents;
 const auto faces=(const unsigned*)hullIndex[lod].contents;
 Tear::Mesh mesh(source,hullMesh[lod].length/24,hullIndex[lod].length/4,w);
 for(Part part:parts[lod]){
    // She is cut as she was armed: the pair is all there is of the battery.
    if(v.batteries&pair98){
       if(!part.shutter){part.start+=part.pair98;part.n-=part.pair98;part.pair98=0;}
       if(part.battery==8)part.n=part.pair98;
    }
    int first=int(mesh.indices.size());
    mesh.batch(faces+part.start,part.n);
    part.start=first;part.n=int(mesh.indices.size())-first;if(part.battery==8)part.pair98=part.n;
    if(part.n)fallen.ranges.push_back(part);
 }
 int offset=int(mesh.indices.size());
 for(int j=0;j<2;j++)if(w.cuts&(1<<j)&&!ownShell(int(fameOf(v))))      // 封住断口的那两面是照旧船的肚子做的
   mesh.faces((const Tear::Vertex*)sealedC[k].contents,sealedCountC[k],w.splitX[j],2*j-1,v.hull);
 fallen.ranges.push_back(Part{offset,int(mesh.indices.size())-offset,-1,31,-1,-1,false});
 fallen.triangles=[dev newBufferWithBytes:mesh.indices.data() length:mesh.indices.size()*4 options:MTLResourceStorageModeShared];
 fallen.points=[dev newBufferWithBytes:mesh.verts.data() length:mesh.verts.size()*24 options:MTLResourceStorageModeShared];
 if(!fallen.points||!fallen.triangles)abort();
 if(duelTrace)fprintf(stderr,"CUTMESH k=%d rough=%d slot=%u primary=%.5f second=%.5f triangles=%u cap=%zu bakeMs=%.3f\n",k,rough,v.hull,w.tearX(0),w.tearX(1),mesh.splitFaces,(mesh.indices.size()-offset)/3,(CACurrentMediaTime()-start)*1000);
 return fallen;
}
