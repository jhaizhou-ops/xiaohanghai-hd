// 苹果的信号处理库，只收单挑配音用到的六个；实现在 odds.mm。缩放和打包的规矩照苹果的
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned long long vDSP_Length;typedef long long vDSP_Stride;typedef struct{double real,imag;}DSPDoubleComplex;typedef struct{double *realp,*imagp;}DSPDoubleSplitComplex;typedef struct FFTD *FFTSetupD;typedef int FFTRadix,FFTDirection;enum{kFFTRadix2=0,kFFTDirection_Forward=1,kFFTDirection_Inverse=-1};
#define FFT_FORWARD 1
#define FFT_INVERSE -1
FFTSetupD vDSP_create_fftsetupD(vDSP_Length log2n,FFTRadix r);void vDSP_destroy_fftsetupD(FFTSetupD s);void vDSP_ctozD(const DSPDoubleComplex *c,vDSP_Stride ic,const DSPDoubleSplitComplex *z,vDSP_Stride iz,vDSP_Length n);void vDSP_ztocD(const DSPDoubleSplitComplex *z,vDSP_Stride iz,DSPDoubleComplex *c,vDSP_Stride ic,vDSP_Length n);void vDSP_fft_zripD(FFTSetupD s,const DSPDoubleSplitComplex *c,vDSP_Stride i,vDSP_Length log2n,FFTDirection d);void vDSP_minv(const float *a,vDSP_Stride i,float *o,vDSP_Length n);void vDSP_maxv(const float *a,vDSP_Stride i,float *o,vDSP_Length n);
#define VV(n) static inline void vv##n(float *o,const float *a,const int *k){for(int i=0;i<*k;i++)o[i]=n(a[i]);}
VV(logf)VV(expf)VV(sinf)VV(cosf)VV(sqrtf)VV(tanhf)static inline void vvsincosf(float *s,float *c,const float *a,const int *k){for(int i=0;i<*k;i++){s[i]=sinf(a[i]);c[i]=cosf(a[i]);}}
#ifdef __cplusplus
}
#endif
