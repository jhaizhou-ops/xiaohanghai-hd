#!/bin/zsh
# 负数开方得“不是数”，两家给的符号位不同，不比（画板里不会拿负数开方）
# immintrin.h 替身和真指令对拍：同一份程序、同样的随机数，编成 x86（真指令，Rosetta 跑）和 ARM（替身），每条指令的结果逐位比。约两秒
D=$(mktemp -d);H=${0:A:h};trap 'rm -r $D' EXIT
/usr/bin/python3 - > $D/t.c <<'P'
I='L(x)';F='F(x)';i='l(x)';f='f(x)'
T=dict(setzero_si256=0)
A={'256i':['add_epi16 II','sub_epi16 II','mullo_epi16 II','mulhi_epu16 II','min_epi32 II','max_epi32 II','cmpeq_epi8 II','unpacklo_epi8 II','unpackhi_epi8 II','packus_epi16 II','shuffle_epi8 II','cvtepu8_epi16 i','cvtepu8_epi32 i','cvttps_epi32 F','broadcastq_epi64 i'],'256':['cvtepi32_ps I','add_ps FF','sub_ps FF','mul_ps FF','fmadd_ps FFF','min_ps FF','max_ps FF','sqrt_ps F','floor_ps F'],'128i':['add_epi32 ii','mullo_epi32 ii','madd_epi16 ii','unpacklo_epi16 ii','packus_epi16 ii','packs_epi32 ii','packus_epi32 ii','cvtepu8_epi32 i','cvttps_epi32 f'],'128':['cvtepi32_ps i','add_ps ff','fmadd_ps fff','max_ps ff'],'int':['testz_si256 II','testc_si256 II','movemask_epi8 I']}
print('#include <immintrin.h>\n#include <stdio.h>\n#include <stdint.h>\n#include <string.h>\nstatic uint64_t s=88172645463325252ull;static uint32_t R(void){s^=s<<13;s^=s>>7;s^=s<<17;return (uint32_t)(s>>16);}')
print('static void fill(void*p,int n,int fl){uint32_t*q=p;const int m=R()%4;for(int i=0;i<n;i++){uint32_t v=R();if(fl){float g=m==3?(float)(int)v:((int)(v%200001)-100000)/(m?97.f:7e4f);if(v%53==0)g=0;memcpy(&v,&g,4);}else if(m==1)v=v&1?0:~0u;else if(m==2)v&=0x00ff00ff;else if(m==3)v=(uint32_t)((int)v>>(v&15));q[i]=v;}}')
print('static __m256i L(void){__m256i v;fill(&v,8,0);return v;}static __m256 F(void){__m256 v;fill(&v,8,1);return v;}static __m128i l(void){__m128i v;fill(&v,4,0);return v;}static __m128 f(void){__m128 v;fill(&v,4,1);return v;}')
print('static uint64_t H;static void eat(const void*p,int n){const uint8_t*q=p;for(int i=0;i<n;i++)H=(H^q[i])*1099511628211ull;}\n#define DO(name,...) {H=14695981039346656037ull;for(int k=0;k<200000;k++){__VA_ARGS__;eat(&r,sizeof r);}printf("%s %016llx\\n",name,(unsigned long long)H);}\nint main(void){')
ty={'I':('__m256i','L'),'F':('__m256','F'),'i':('__m128i','l'),'f':('__m128','f')}
for t,ops in A.items():
    for o in ops:
        n,a=o.split();pre='_mm' if t.startswith('128') else '_mm256';rt={'256i':'__m256i','256':'__m256','128i':'__m128i','128':'__m128','int':'int'}[t]
        sq='a0=_mm256_mul_ps(a0,a0);' if n=='sqrt_ps' else '';d=''.join(f'{ty[c][0]} a{k}={ty[c][1]}();' for k,c in enumerate(a));print(f'DO("{pre}_{n}",{d.replace(",","")}{sq}{rt} r={pre}_{n}({",".join(f"a{k}" for k in range(len(a)))}))')
print('DO("srli",__m128i a=l();__m128i r=_mm_srli_epi32(a,8))DO("shuflo",__m256i a=L();__m256i r=_mm256_shufflelo_epi16(a,0x1b))DO("shufhi",__m256i a=L();__m256i r=_mm256_shufflehi_epi16(a,0xff))DO("hi128",__m256 a=F();__m128 r=_mm256_extractf128_ps(a,1))DO("lo128",__m256 a=F();__m128 r=_mm256_castps256_ps128(a))DO("join",__m128 a=f();__m128 b=f();__m256 r=_mm256_set_m128(a,b))')
print('static int T[4096];for(int i=0;i<4096;i++)T[i]=R();DO("gather",int q[8];for(int j=0;j<8;j++)q[j]=R()%4096;__m256i r=_mm256_i32gather_epi32(T,_mm256_loadu_si256((void*)q),4))return 0;}')
P
clang -arch x86_64 -mavx2 -mfma -O2 -ffp-contract=off -w $D/t.c -o $D/x || exit 1;clang -arch arm64 -O2 -ffp-contract=off -w -I $H/inc $D/t.c -o $D/a || exit 1
$D/x > $D/x.txt;$D/a > $D/a.txt;n=$(wc -l < $D/x.txt);diff $D/x.txt $D/a.txt | grep '^[<>]' | awk '{print $2}' | sort -u;echo "$((n)) 条指令，每条二十万组：期望不同 0 条 → 真结果 $(diff $D/x.txt $D/a.txt | grep -c '^<') 条"
