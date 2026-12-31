// 显卡检查：这台手机的 Vulkan 有没有我们要的那些功能。只查不画，不开窗口，不写盘，不联网。编法和用法见旁边的《说明.md》。
// 打三种结果：[有] [没有] [看着办]（没有也能跑，或只是记个数）。最后汇总，并真的按全套要求建一次设备。
#include <dlfcn.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#ifndef VK_API_VERSION_1_3
#error "vulkan.h 太旧，没有 1.3。从 github.com/KhronosGroup/Vulkan-Headers 拿一份，用 -I 指过去"
#endif
#define COUNT(a) ((int)(sizeof(a)/sizeof *(a)))
static FILE *out;static int bad,soft;static char lost[8192];
static void need(int ok,int must,const char *name,const char *why){
    fprintf(out,"%s %-52s %s\n",ok?"[有]    ":must?"[没有]  ":"[看着办]",name,why);
    if(!ok){if(must){bad++;}else soft++;const size_t n=strlen(lost);snprintf(lost+n,sizeof lost-n,"  %s %s\n",must?"缺":"少",name);}
}
static void limit(uint64_t v,uint64_t want,int must,const char *name){char s[96];snprintf(s,sizeof s,"实际 %llu，要 %llu",(unsigned long long)v,(unsigned long long)want);need(v>=want,must,name,s);}
static const char *result(VkResult r){static char s[32];switch(r){case VK_SUCCESS:return "成功";case VK_ERROR_FEATURE_NOT_PRESENT:return "缺功能（FEATURE_NOT_PRESENT）";case VK_ERROR_EXTENSION_NOT_PRESENT:return "缺扩展（EXTENSION_NOT_PRESENT）";case VK_ERROR_INCOMPATIBLE_DRIVER:return "驱动不认（INCOMPATIBLE_DRIVER）";case VK_ERROR_OUT_OF_DEVICE_MEMORY:return "显存不够";case VK_ERROR_OUT_OF_HOST_MEMORY:return "内存不够";default:snprintf(s,sizeof s,"错误 %d",(int)r);return s;}}

// 功能单子。must=1：我们的着色器或画法真用到，缺了要改画法；must=0：建设备时顺手要的，缺了多半删一行就行
#define YES 1
#define EASY 0
typedef struct{const char *name;size_t at;int must;const char *why;}Want;
#define W(S,f,m,w) {#f,offsetof(S,f),m,w}
static const Want W0[]={
    W(VkPhysicalDeviceFeatures,shaderInt64,EASY,"零件里带的着色器不要它：64 位拆成了两个 32 位"),
    W(VkPhysicalDeviceFeatures,shaderInt16,YES,"16 位整数"),
    W(VkPhysicalDeviceFeatures,shaderStorageImageReadWithoutFormat,YES,"读可写贴图时不报格式：单挑、群战"),
    W(VkPhysicalDeviceFeatures,shaderStorageImageWriteWithoutFormat,YES,"写可写贴图时不报格式：到处用"),
    W(VkPhysicalDeviceFeatures,vertexPipelineStoresAndAtomics,EASY,"现在的着色器不要它"),
    W(VkPhysicalDeviceFeatures,fragmentStoresAndAtomics,YES,"像素着色器里写贴图、写缓冲"),
    W(VkPhysicalDeviceFeatures,independentBlend,YES,"几张画布各用各的混合"),
    W(VkPhysicalDeviceFeatures,shaderSampledImageArrayDynamicIndexing,YES,"贴图大表按号取"),
    W(VkPhysicalDeviceFeatures,shaderStorageImageArrayDynamicIndexing,YES,"可写贴图大表按号取"),
    W(VkPhysicalDeviceFeatures,shaderClipDistance,EASY,"水线以下切掉；没有就换 …Cut 那一对，像素自己丢"),
    W(VkPhysicalDeviceFeatures,textureCompressionASTC_LDR,YES,"素材全是 ASTC；没有就得解开，占用翻几倍"),
    W(VkPhysicalDeviceFeatures,samplerAnisotropy,EASY,"斜着看更清楚"),
    W(VkPhysicalDeviceFeatures,drawIndirectFirstInstance,EASY,"由显卡自己定画几份"),
    W(VkPhysicalDeviceFeatures,depthBiasClamp,EASY,"影子的偏移封顶"),
};
static const Want W1[]={
    W(VkPhysicalDeviceVulkan11Features,storageBuffer16BitAccess,YES,"缓冲里直接读写 16 位数"),
    W(VkPhysicalDeviceVulkan11Features,uniformAndStorageBuffer16BitAccess,EASY,"着色器没有声明用它"),
};
static const Want W2[]={
    W(VkPhysicalDeviceVulkan12Features,bufferDeviceAddress,YES,"所有缓冲都按地址取，没有退路"),
    W(VkPhysicalDeviceVulkan12Features,descriptorIndexing,YES,"贴图大表"),
    W(VkPhysicalDeviceVulkan12Features,runtimeDescriptorArray,YES,"贴图大表不写死长度"),
    W(VkPhysicalDeviceVulkan12Features,descriptorBindingPartiallyBound,YES,"大表里允许有空格子"),
    W(VkPhysicalDeviceVulkan12Features,descriptorBindingSampledImageUpdateAfterBind,YES,"大表绑上以后还能改"),
    W(VkPhysicalDeviceVulkan12Features,descriptorBindingStorageImageUpdateAfterBind,YES,"同上，可写的那张"),
    W(VkPhysicalDeviceVulkan12Features,descriptorBindingUpdateUnusedWhilePending,YES,"显卡在用时能改没用到的格子"),
    W(VkPhysicalDeviceVulkan12Features,scalarBlockLayout,YES,"结构按 C 的排法"),
    W(VkPhysicalDeviceVulkan12Features,shaderFloat16,YES,"半精度"),
    W(VkPhysicalDeviceVulkan12Features,shaderInt8,YES,"8 位整数"),
    W(VkPhysicalDeviceVulkan12Features,storageBuffer8BitAccess,YES,"缓冲里直接读写 8 位数"),
    W(VkPhysicalDeviceVulkan12Features,timelineSemaphore,YES,"每批活靠它报做完"),
    W(VkPhysicalDeviceVulkan12Features,shaderOutputLayer,EASY,"只有港里小船的影子用，没有就不画"),
    W(VkPhysicalDeviceVulkan12Features,hostQueryReset,EASY,"量耗时用"),
    W(VkPhysicalDeviceVulkan12Features,uniformBufferStandardLayout,EASY,"有上面那条排法就够"),
    W(VkPhysicalDeviceVulkan12Features,shaderSampledImageArrayNonUniformIndexing,EASY,"着色器没有声明用它"),
    W(VkPhysicalDeviceVulkan12Features,vulkanMemoryModel,EASY,"着色器没有声明用它"),
    W(VkPhysicalDeviceVulkan12Features,vulkanMemoryModelDeviceScope,EASY,"着色器没有声明用它"),
    W(VkPhysicalDeviceVulkan12Features,shaderSubgroupExtendedTypes,EASY,"只有海面水花两处用到分组运算"),
};
static const Want W3[]={
    W(VkPhysicalDeviceVulkan13Features,dynamicRendering,YES,"不建渲染通道对象，直接开画"),
    W(VkPhysicalDeviceVulkan13Features,synchronization2,YES,"等待和换状态都用新写法"),
    W(VkPhysicalDeviceVulkan13Features,shaderDemoteToHelperInvocation,YES,"像素丢弃的写法"),
    W(VkPhysicalDeviceVulkan13Features,maintenance4,EASY,"着色器里按参数定分组大小时要"),
};
static void features(const char *title,const Want *w,int n,const void *have){fprintf(out,"\n—— %s ——\n",title);for(int i=0;i<n;i++)need(*(const VkBool32*)((const char*)have+w[i].at)!=0,w[i].must,w[i].name,w[i].why);}
// 建设备时照单子打开：only=1 只开“必须”的
static void ask(const Want *w,int n,void *f,int only){for(int i=0;i<n;i++)if(w[i].must||!only)*(VkBool32*)((char*)f+w[i].at)=VK_TRUE;}

// 格式：S 当贴图读，L 放大缩小时插值，C 当画布，B 画布上能混合，I 着色器能写，D 当深度
typedef struct{VkFormat f;const char *name,*want;}Fmt;
#define F(x,w) {VK_FORMAT_##x,#x,w}
static const Fmt formats[]={
    F(R8G8B8A8_UNORM,"SLCBI"),
    F(R8G8B8A8_SRGB,"SL"),
    F(B8G8R8A8_UNORM,"SLCB"),
    F(R16G16B16A16_SFLOAT,"SLCBI"),
    F(R32G32B32A32_SFLOAT,"SI"),
    F(R8_UNORM,"SLCI"),
    F(R8G8_UNORM,"SLC"),
    F(R16_SFLOAT,"SLC"),
    F(R16G16_SFLOAT,"SLI"),
    F(R32_SFLOAT,"S"),
    F(R16G16_UINT,"SC"),
    F(D16_UNORM,"SD"),
    F(D32_SFLOAT,"SD"),
    F(ASTC_4x4_UNORM_BLOCK,"SL"),
    F(ASTC_5x5_UNORM_BLOCK,"SL"),
    F(ASTC_6x6_UNORM_BLOCK,"SL"),
    F(ASTC_8x8_UNORM_BLOCK,"SL"),
};
static int fits(VkFormatFeatureFlags f,char c){return c=='S'?!!(f&VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT):c=='L'?!!(f&VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT):c=='C'?!!(f&VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT):c=='B'?!!(f&VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT):c=='I'?!!(f&VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT):!!(f&VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);}

int vkcheck(FILE *to){                                       // 想塞进现成的应用里跑，就编时加 -DVKCHECK_LIB，从应用里叫这个函数，to 给一个日志文件
    out=to;bad=soft=0;lost[0]=0;fprintf(out,"显卡检查 第 1 版\n");
    void *lib=dlopen("libvulkan.so",RTLD_NOW);if(!lib)lib=dlopen("libvulkan.so.1",RTLD_NOW);
    if(!lib){fprintf(out,"[没有]   装不上 libvulkan.so：%s\n",dlerror());return 1;}
    PFN_vkGetInstanceProcAddr gip=(PFN_vkGetInstanceProcAddr)dlsym(lib,"vkGetInstanceProcAddr");if(!gip){fprintf(out,"[没有]   vkGetInstanceProcAddr\n");return 1;}
    #define G(i,n) PFN_##n n=(PFN_##n)gip(i,#n)
    G(0,vkEnumerateInstanceVersion);G(0,vkCreateInstance);G(0,vkEnumerateInstanceExtensionProperties);uint32_t v=VK_API_VERSION_1_0;if(vkEnumerateInstanceVersion)vkEnumerateInstanceVersion(&v);
    fprintf(out,"装载器版本 %u.%u.%u\n",VK_API_VERSION_MAJOR(v),VK_API_VERSION_MINOR(v),VK_API_VERSION_PATCH(v));
    static VkExtensionProperties ix[256];uint32_t nix=256;vkEnumerateInstanceExtensionProperties(0,&nix,ix);
    VkApplicationInfo ai={VK_STRUCTURE_TYPE_APPLICATION_INFO,0,"vkcheck",1,"vkcheck",1,VK_API_VERSION_1_3};VkInstanceCreateInfo ic={VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,0,0,&ai,0,0,0,0};VkInstance in;VkResult r=vkCreateInstance(&ic,0,&in);
    if(r){fprintf(out,"[没有]   按 1.3 建实例：%s\n",result(r));return 1;}
    G(in,vkEnumeratePhysicalDevices);G(in,vkGetPhysicalDeviceProperties2);G(in,vkGetPhysicalDeviceFeatures2);G(in,vkGetPhysicalDeviceFormatProperties);G(in,vkEnumerateDeviceExtensionProperties);G(in,vkGetPhysicalDeviceMemoryProperties);G(in,vkGetPhysicalDeviceQueueFamilyProperties);G(in,vkCreateDevice);G(in,vkGetDeviceProcAddr);G(in,vkDestroyInstance);
    uint32_t n=1;VkPhysicalDevice pd;r=vkEnumeratePhysicalDevices(in,&n,&pd);if(r<0||!n){fprintf(out,"[没有]   一块显卡都没找到\n");return 1;}

    // —— 是什么显卡 ——
    VkPhysicalDeviceVulkan12Properties p12={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES};VkPhysicalDeviceSubgroupProperties sg={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES};VkPhysicalDeviceProperties2 p={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,0};
    vkGetPhysicalDeviceProperties2(pd,&p);const uint32_t api=p.properties.apiVersion;const int one2=api>=VK_API_VERSION_1_2,one3=api>=VK_API_VERSION_1_3;sg.pNext=one2?&p12:0;p.pNext=&sg;vkGetPhysicalDeviceProperties2(pd,&p);const VkPhysicalDeviceLimits *l=&p.properties.limits;
    fprintf(out,"显卡 %s，厂商 %#x，型号 %#x，驱动 %#x %s %s\n",p.properties.deviceName,p.properties.vendorID,p.properties.deviceID,p.properties.driverVersion,p12.driverName,p12.driverInfo);
    char s[160];snprintf(s,sizeof s,"实际 %u.%u.%u",VK_API_VERSION_MAJOR(api),VK_API_VERSION_MINOR(api),VK_API_VERSION_PATCH(api));fprintf(out,"\n—— 版本 ——\n");need(one3,YES,"显卡的 Vulkan 1.3",s);
    if(!one3)fprintf(out,"         （不到 1.3：1.3 的几样功能看下面扩展里有没有同名的顶上）\n");

    // —— 扩展 ——
    static VkExtensionProperties x[1024];uint32_t nx=1024;vkEnumerateDeviceExtensionProperties(pd,0,&nx,x);
    #define HAS(name) ({int h_=0;for(uint32_t i_=0;i_<nx;i_++)if(!strcmp(x[i_].extensionName,name))h_=1;h_;})
    #define IHAS(name) ({int h_=0;for(uint32_t i_=0;i_<nix;i_++)if(!strcmp(ix[i_].extensionName,name))h_=1;h_;})
    fprintf(out,"\n—— 扩展 ——\n");
    need(IHAS("VK_KHR_surface"),YES,"VK_KHR_surface","上屏");
    if(IHAS("VK_KHR_android_surface"))need(1,YES,"VK_KHR_android_surface","安卓的窗口");else need(IHAS("VK_OHOS_surface"),YES,"VK_OHOS_surface","鸿蒙的窗口");
    need(HAS("VK_KHR_swapchain"),YES,"VK_KHR_swapchain","上屏");
    need(HAS("VK_KHR_present_id")&&HAS("VK_KHR_present_wait"),EASY,"VK_KHR_present_id ＋ present_wait","知道哪一张几时上屏；没有就按钟点估");
    need(HAS("VK_EXT_fragment_shader_interlock"),EASY,"VK_EXT_fragment_shader_interlock","手机上多半没有，已备了另一种画法");
    if(!one3){static const char *const K[]={"VK_KHR_dynamic_rendering","VK_KHR_synchronization2","VK_EXT_shader_demote_to_helper_invocation","VK_KHR_maintenance4","VK_KHR_buffer_device_address","VK_EXT_descriptor_indexing","VK_KHR_timeline_semaphore","VK_EXT_scalar_block_layout","VK_KHR_shader_float16_int8","VK_KHR_8bit_storage","VK_EXT_shader_viewport_index_layer","VK_EXT_host_query_reset"};for(int i=0;i<COUNT(K);i++)fprintf(out,"%s %s\n",HAS(K[i])?"[有]    ":"[看着办]",K[i]);}

    // —— 功能 ——
    VkPhysicalDeviceVulkan13Features f3={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};VkPhysicalDeviceVulkan12Features f2={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,one3?&f3:0};VkPhysicalDeviceVulkan11Features f1={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,one2?&f2:0};VkPhysicalDeviceFeatures2 f={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,one2?&f1:0};vkGetPhysicalDeviceFeatures2(pd,&f);
    if(!one2)fprintf(out,"\n（显卡不到 1.2，下面 1.1、1.2、1.3 三组问不到，一律记成没有）\n");
    features("功能：基础",W0,COUNT(W0),&f.features);features("功能：1.1",W1,COUNT(W1),&f1);features("功能：1.2",W2,COUNT(W2),&f2);features("功能：1.3",W3,COUNT(W3),&f3);

    // —— 上限 ——
    fprintf(out,"\n—— 上限 ——\n");
    limit(l->maxImageDimension2D,4096,YES,"maxImageDimension2D");limit(l->maxImageDimension3D,256,YES,"maxImageDimension3D");limit(l->maxImageArrayLayers,256,YES,"maxImageArrayLayers");
    limit(p12.maxDescriptorSetUpdateAfterBindSampledImages,8192,YES,"maxDescriptorSetUpdateAfterBindSampledImages");limit(p12.maxPerStageDescriptorUpdateAfterBindSampledImages,8192,YES,"maxPerStageDescriptorUpdateAfterBindSampledImages");
    limit(p12.maxDescriptorSetUpdateAfterBindStorageImages,4096,YES,"maxDescriptorSetUpdateAfterBindStorageImages");limit(p12.maxPerStageDescriptorUpdateAfterBindStorageImages,4096,YES,"maxPerStageDescriptorUpdateAfterBindStorageImages");
    limit(p12.maxDescriptorSetUpdateAfterBindSamplers,256,YES,"maxDescriptorSetUpdateAfterBindSamplers");limit(p12.maxPerStageDescriptorUpdateAfterBindSamplers,256,YES,"maxPerStageDescriptorUpdateAfterBindSamplers");limit(p12.maxPerStageUpdateAfterBindResources,8192+4096+256,YES,"maxPerStageUpdateAfterBindResources");
    limit(l->maxDescriptorSetUniformBuffersDynamic,4,YES,"maxDescriptorSetUniformBuffersDynamic");limit(l->maxBoundDescriptorSets,2,YES,"maxBoundDescriptorSets");limit(l->maxUniformBufferRange,800,YES,"maxUniformBufferRange");
    limit(l->maxComputeWorkGroupInvocations,256,YES,"maxComputeWorkGroupInvocations");limit(l->maxComputeWorkGroupSize[0],256,YES,"maxComputeWorkGroupSize[0]");limit(l->maxComputeSharedMemorySize,16384,YES,"maxComputeSharedMemorySize");limit(l->maxColorAttachments,4,YES,"maxColorAttachments");limit(l->maxClipDistances,1,YES,"maxClipDistances");
    need(l->framebufferColorSampleCounts&l->framebufferDepthSampleCounts&4,YES,"四倍抗锯齿的画布","颜色和深度都要能开四倍");
    limit(l->maxMemoryAllocationCount,1024,EASY,"maxMemoryAllocationCount");
    fprintf(out,"         对齐：uniform %llu，storage %llu；计时一格 %.2f 纳秒；各向异性最多 %.0f\n",(unsigned long long)l->minUniformBufferOffsetAlignment,(unsigned long long)l->minStorageBufferOffsetAlignment,l->timestampPeriod,l->maxSamplerAnisotropy);
    const VkSubgroupFeatureFlags so=VK_SUBGROUP_FEATURE_BASIC_BIT|VK_SUBGROUP_FEATURE_ARITHMETIC_BIT|VK_SUBGROUP_FEATURE_BALLOT_BIT;snprintf(s,sizeof s,"一组 %u 个，会 %#x，在哪几段 %#x；海面水花两处用",sg.subgroupSize,sg.supportedOperations,sg.supportedStages);
    need((sg.supportedOperations&so)==so&&sg.supportedStages&VK_SHADER_STAGE_COMPUTE_BIT,YES,"分组运算：基本、求和、挑头一个",s);

    // —— 格式 ——
    fprintf(out,"\n—— 贴图格式 ——  S 当贴图读  L 能插值  C 当画布  B 能混合  I 着色器能写  D 当深度\n");
    for(int i=0;i<COUNT(formats);i++){VkFormatProperties q;vkGetPhysicalDeviceFormatProperties(pd,formats[i].f,&q);char have[8],miss[8];int a=0,b=0;for(const char *c="SLCBID";*c;c++)if(fits(q.optimalTilingFeatures,*c))have[a++]=*c;have[a]=0;for(const char *c=formats[i].want;*c;c++)if(!fits(q.optimalTilingFeatures,*c))miss[b++]=*c;miss[b]=0;snprintf(s,sizeof s,"要 %-5s 有 %-6s%s%s",formats[i].want,have,b?" 少 ":"",miss);need(!b,YES,formats[i].name,s);}

    // —— 内存 ——
    VkPhysicalDeviceMemoryProperties m;vkGetPhysicalDeviceMemoryProperties(pd,&m);fprintf(out,"\n—— 内存 ——\n");int shared=0,cached=0,lazy=0;
    for(uint32_t i=0;i<m.memoryHeapCount;i++)fprintf(out,"         堆 %u：%llu MB，标志 %#x\n",i,(unsigned long long)(m.memoryHeaps[i].size>>20),m.memoryHeaps[i].flags);
    for(uint32_t i=0;i<m.memoryTypeCount;i++){const VkMemoryPropertyFlags t=m.memoryTypes[i].propertyFlags;fprintf(out,"         种类 %u：堆 %u%s%s%s%s%s\n",i,m.memoryTypes[i].heapIndex,t&1?" 显卡近":"",t&2?" 处理器可见":"",t&4?" 自动同步":"",t&8?" 带缓存":"",t&16?" 不落地":"");shared|=(t&7)==7;cached|=(t&14)==14;lazy|=!!(t&16);}
    need(shared,YES,"处理器和显卡同一份、自动同步","手机只留一份，不来回抄");need(cached,EASY,"带缓存又自动同步","处理器读显卡写的东西时快");need(lazy,EASY,"不落地的画布","片上算完就扔，省内存");

    // —— 真建一次 ——
    VkQueueFamilyProperties qf[16];uint32_t nq=16,g=0;vkGetPhysicalDeviceQueueFamilyProperties(pd,&nq,qf);while(g<nq&&!(qf[g].queueFlags&VK_QUEUE_GRAPHICS_BIT))g++;fprintf(out,"\n—— 真建一次设备 ——\n");
    if(g<nq){fprintf(out,"         队列 %u，标志 %#x，计时位数 %u\n",g,qf[g].queueFlags,qf[g].timestampValidBits);
        for(int only=0;only<2;only++){
            VkPhysicalDeviceVulkan13Features a3={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};VkPhysicalDeviceVulkan12Features a2={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,one3?&a3:0};VkPhysicalDeviceVulkan11Features a1={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,&a2};VkPhysicalDeviceFeatures2 a={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,one2?&a1:0};
            ask(W0,COUNT(W0),&a.features,only);ask(W1,COUNT(W1),&a1,only);ask(W2,COUNT(W2),&a2,only);ask(W3,COUNT(W3),&a3,only);
            const float pr=1;VkDeviceQueueCreateInfo qc={VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,0,0,g,1,&pr};const char *sw="VK_KHR_swapchain";VkDeviceCreateInfo dc={VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,&a,0,1,&qc,0,0,HAS("VK_KHR_swapchain")?1u:0u,&sw};VkDevice d;r=one2?vkCreateDevice(pd,&dc,0,&d):VK_ERROR_FEATURE_NOT_PRESENT;
            need(r==VK_SUCCESS&&one3,only?YES:EASY,only?"只开“必须”的功能，建设备":"单子上的功能全开，建设备",result(r));if(r)continue;
            // 那张贴图大表：8192 张只读、4096 张可写、256 个采样器，绑上以后还能改
            #define H(n) PFN_##n n=(PFN_##n)vkGetDeviceProcAddr(d,#n)
            H(vkCreateDescriptorSetLayout);H(vkCreateDescriptorPool);H(vkAllocateDescriptorSets);H(vkDestroyDescriptorPool);H(vkDestroyDescriptorSetLayout);H(vkDestroyDevice);
            VkDescriptorSetLayoutBinding b[3]={{0,VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,8192,VK_SHADER_STAGE_ALL,0},{1,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,4096,VK_SHADER_STAGE_ALL,0},{2,VK_DESCRIPTOR_TYPE_SAMPLER,256,VK_SHADER_STAGE_ALL,0}};const VkDescriptorBindingFlags u=VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT|VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT|VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT,uu[3]={u,u,u};
            VkDescriptorSetLayoutBindingFlagsCreateInfo bf={VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,0,3,uu};VkDescriptorSetLayoutCreateInfo lc={VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,&bf,VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,3,b};VkDescriptorSetLayout sl=0;VkDescriptorPool po=0;VkDescriptorSet ds;
            VkDescriptorPoolSize ps[3]={{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,8192},{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,4096},{VK_DESCRIPTOR_TYPE_SAMPLER,256}};VkDescriptorPoolCreateInfo pc={VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,0,VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT,1,3,ps};
            r=vkCreateDescriptorSetLayout(d,&lc,0,&sl);if(!r)r=vkCreateDescriptorPool(d,&pc,0,&po);if(!r){VkDescriptorSetAllocateInfo da={VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,0,po,1,&sl};r=vkAllocateDescriptorSets(d,&da,&ds);}if(only||r)need(r==VK_SUCCESS,YES,"建那张贴图大表",result(r));
            if(po)vkDestroyDescriptorPool(d,po,0);if(sl)vkDestroyDescriptorSetLayout(d,sl,0);vkDestroyDevice(d,0);}}
    else need(0,YES,"能画图的队列","一条都没有");

    fprintf(out,"\n—— 这块显卡报的全部扩展（%u 个）——\n",nx);for(uint32_t i=0;i<nx;i++)fprintf(out,"%s%s",x[i].extensionName,i%3==2||i+1==nx?"\n":"  ");
    fprintf(out,"\n—— 结论 ——\n必须的缺 %d 样，可让步的少 %d 样。\n%s%s\n",bad,soft,lost,bad?"":"必须的都有：现有画法可以直接试。");fprintf(out,"检查完\n");
    vkDestroyInstance(in,0);fflush(out);return bad!=0;
}
#ifndef VKCHECK_LIB
int main(int n,char **a){FILE *f=n>1?fopen(a[1],"w"):stdout;if(!f){perror(a[1]);return 2;}const int r=vkcheck(f);if(f!=stdout)fclose(f);return r;}
#endif
