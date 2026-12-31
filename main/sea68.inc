 // The colour of the water itself. Half precision is finer than the screen
 // shows; places and slopes above stay in full.
 half3 broadH=half3(broad),LH=half3(L),VH=half3(V);
 half4 aH=half4(a),bH=half4(b),cH=half4(c);
 half heightH=half(height),directH=half(direct),upH=half(up),glH=half(gl),swellH=half(swell),agitationH=half(agitation),distantH=half(distant);
 half2 slopeH=half2(slope);
 half pxH=half(px),ambientH=half(E.ambient),veilH=half(E.veil),overcastH=half(p.overcast);
// A dark body colour under a much lighter vault. Separate the reflected
// sky from the face of the swell. A patch of sky is cut into short pieces
// by the medium and short waves even when no sun disc is in reflection.
 half day68=half(p.skyTime.y)*(1.h-.80h*half(p.skyTime.z));
 half open68=day68*(1.h-overcastH);
 half shore68H=.48h*half(v.basin61.x)+.24h*half(v.basin61.y)+.28h*half(v.weather.w);
 half tilt68=dot(broadH.xz,LH.xz);
 half faceLight=saturate(.43h+dot(broadH,LH)*.58h+.22h*slopeH.y+.06h*heightH);
 half faceSkyH=saturate(.49h+.14h*heightH+.66h*broadH.z+.15h*aH.w);
 half pinch68=aH.w+.74h*bH.w+.33h*cH.w;
 half glazeH=smoothstep(.20h,.99h,pinch68+.21h*heightH);
 half glass=smoothstep(.14h,.72h,pinch68+.09h*heightH);
 half edgeLight=saturate(.42h-.85h*tilt68);
 half through59=saturate(.43h+.18h*heightH-.61h*broadH.z-.16h*tilt68+.17h*shore68H);
 half3 basin68=mix(half3(.034h,.126h,.198h),half3(.054h,.231h,.332h),through59);
 half3 clear68=mix(half3(.019h,.108h,.191h),half3(.043h,.256h,.363h),through59);
 half3 seaH=mix(basin68,clear68,open68);
#ifdef VOYAGE97
 half suspension=half(v.coast.x)*(.81h+.23h*half(v.weather.w));
 half plume=saturate(.38h+1.22h*(half(v.weather.y)-.46h)+.47h*(half(v.weather.w)-.5h)+.25h*bH.w);
 seaH*=half3(p.waterTone.xyz);
 half3 localSea=mix(half3(.015h,.099h,.158h),half3(.027h,.306h,.364h),through59);
 localSea+=plume*half3(.030h,.042h,.026h);
 seaH=mix(seaH,localSea,half(p.worldWeight)*.76h*open68);
 seaH=mix(seaH,mix(half3(.088h,.191h,.144h),half3(.21h,.376h,.275h),through59),suspension);
#endif
 seaH*=.74h+.21h*ambientH+.34h*directH*faceLight;
 seaH+=half3(.009h,.045h,.037h)*(shore68H-.42h)*open68;
 seaH+=half3(.028h,.092h,.084h)*glass*(.47h*ambientH+directH*edgeLight);
 seaH*=.89h+.11h*smoothstep(-1.25h,.42h,heightH);
 half3 fogH=mix(half3(.725h,.81h,.91h),half3(.44h,.532h,.61h),veilH);
 half3 vault=mix(half3(.284h,.493h,.747h),half3(.198h,.277h,.361h),veilH);
 half3 skyH=mix(fogH,vault,saturate(abs(R.y)*1.53h));
 const float3 heaven=float3(R.x,abs(R.y),max(.22,R.z));const float aside=.5f*abs(heaven.x)/(wide(p)*heaven.z);      // 0.5 是画面边上
 float viewMask=(1.-smoothstep(.48,.57,aside))*(1.-smoothstep(.07,.21,abs(R.y)));
 if(viewMask>0.h && R.z>0.h){
   half3 reflected=half3(clouds.sample(skyRound,skyLook(heaven,p),level(0)).rgb);
   skyH=mix(skyH,reflected,.68h*saturate(R.z*1.9h)*viewMask);
 }
 half upWide=saturate(dot(broadH,VH));
 half integratedH=smoothstep(.085h,.51h,pxH);
 half gf=1.h-mix(upH,upWide,.16h*veilH);
 half fres=.026h+.94h*gf*gf*gf*gf*(.26h+.74h*gf);
 half facet68=saturate(.51h+1.92h*(upWide-upH)+.94h*bH.w+.59h*cH.w-.24h*slopeH.x);
 half return68=(.54h+.46h*facet68)*(.79h+.18h*ambientH+.08h*directH);
 half reflectionH=mix((.077h+.71h*fres+.088h*gf)*return68,.39h+.12h*glH*directH,.43h*integratedH+.43h*distantH);
 reflectionH*=1.h-.47h*agitationH;
 skyH*=1.h-half3(.32h,.21h,.17h)*open68;
 half3 colH=mix(seaH,skyH,saturate(reflectionH));
 colH+=half3(.099h,.109h,.126h)*(facet68-.51h)*(.55h+.49h*ambientH)*(1.h-.78h*integratedH);
