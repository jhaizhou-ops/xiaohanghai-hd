// Both rigs have a forward square course and a lateen mizzen.
// The nao also carries a short topsail on the same braced axis.
bool squareUpper(int j,constant Params& p){return p.hull>=5?j>=3:j==2;}
int squareAxis(int j,constant Params& p){return p.hull>=5 && (j==2||j==3)?2:0;}
float squareSet(int j,constant Params& p){return squareUpper(j,p)?p.reef.y:p.reef.x;}
float3 squareTurn(float3 P,int j,constant Params& p){
 float2 pivot=float2(lateenPivot(j,p.hull),0.);
 P.xz=pivot+swing(P.xz-pivot,p.brace[squareAxis(j,p)]+p.fend107[squareAxis(j,p)]);
 return P;
}
float3 flatCourse(float3 a,float3 b,float3 c,float u,float v){
 float3 P=mix(a,c,v);
 P.z=mix(P.z,-P.z,u);return P;
}
SailPoint squarePanel(float3 point,float2 uv,int j,constant Params& p){
 float3 a=cvCorner(j,p.hull,0),b=cvCorner(j,p.hull,1),c=cvCorner(j,p.hull,2);
 float u=uv.x,v=max(0.f,uv.y);
 float set=squareSet(j,p),packed=1.-set;
 float drop=a.y-c.y;
 bool roll=uv.y<0.;
 TakeUp f=takeUp(u,packed,drop,roll?-1.-uv.y:0.,float3(0,-1,0),float3(1,0,0));
 float3 P=flatCourse(a,b,c,u,v*set);
 if(!roll)P+=point-flatCourse(a,b,c,u,v);
 P+=f.offset*(1.-smoothstep(0.,.3,v));
 float pressure=p.pressure[p.hull>=5?squareAxis(j,p):j], taut=abs(pressure);
 float cross=sin(u*3.14159265), arch=sin(v*3.14159265);
 float slack=1.-taut;
 float gust=sin(4.5*p.t+8.*u+6.*v);
 float force=pressure*(.29+.71*cross)*(.92+.08*gust);
 float folds=.079*sin(29.*u+.82*sin(2.*p.t+v*7.))+.047*sin(43.*u+v*8.-p.t);
 float tip=slack*saturate(p.flow.z)*sin(7.81*p.t+13.*u+2.*v)*.29;
 float lean=arch*(force*(squareUpper(j,p)?1.26:2.51)+folds*(.78+slack)+tip);
 P.x+=set*(lean+v*cross*(.64*pressure+tip));
 // Cloth is pressed against the spar when backed. A smooth transition
 // keeps the leading seams clear of the mast when the wind reverses.
 float gap=lateenPivot(j,p.hull)+.49-.18*P.z*P.z;
 float edge=saturate(1.-abs(P.x-gap)/.44);
 P.x=max(P.x,gap)+.11*edge*edge;
 P.y+=set*cross*(v*(.85+.22*gust)*taut-.29*slack*arch);
 return {P,float2(u,roll?f.feed:packed+set*v),half3(float3(u,roll?-1.-uv.y:-v-.01,f.radial))};
}
float3 squareLine(float3 P,float2 uv,int j,constant Params& p){
 int end=int(uv.y);
 float3 a=cvCorner(j,p.hull,0),b=cvCorner(j,p.hull,1),c=cvCorner(j,p.hull,2);
 float u=float(end%2);
 float3 pin=flatCourse(a,b,c,u,float(end>=2));
 float3 moved=squareTurn(flatCourse(a,b,c,u,end>=2?squareSet(j,p):0.),j,p);
 if(squareUpper(j,p) && end>=2){
   float3 anchor=cvCorner(squareAxis(j,p),p.hull,end%2)+float3(0,.19,0);
   P+=(squareTurn(anchor,j,p)-anchor)*uv.x;
 }
 P+=(moved-pin)*(1.-uv.x);
 P.y-=.18*sin(uv.x*3.14159265)*(1.19-abs(p.pressure[p.hull>=5?squareAxis(j,p):j]));
 return P;
}
