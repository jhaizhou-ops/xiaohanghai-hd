// A narrow directional packet in the existing 311-unit long band.
// Sum complex coefficients once at startup. The same dispersion,
// displacement, normals and breaking history then drive sea and hulls.
// Each direction has a different focus phase. No hull, track or clock
// event is consulted while the fleet passes through the packet.
if(!flat && (s==1 || s==3) && !getenv("NO_GROUP67")){
    float weight[12][7]{},total=0.f;
    for(int k=1;k<=12;k++)for(int j=-3;j<=3;j++){
       float a=(float(k)-5.95f)/1.38f,b=(float(j)+.082f*k)/.78f;
       float w=expf(-.5f*(a*a+b*b));
       weight[k-1][j+3]=w;total+=w;
    }
    for(int k=1;k<=12;k++)for(int j=-3;j<=3;j++){
       int n=((j+N)%N)*N+(N-k);
       float phase=v[n].omega*5.66f-2*M_PI*(-k*24.f+j*31.f)/sizes[0];
       float amp=(s==1?1.56f:.62f)*weight[k-1][j+3]/total;
       v[n].re+=amp*cosf(phase);
       v[n].im+=amp*sinf(phase);
    }
}
