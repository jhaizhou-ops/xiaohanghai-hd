// 只编不画：pipec.exe 着色器.spv… 一份一个子进程，说编得成、报错还是把驱动编崩了。找驱动毛病、比写法用，几秒一份，不用开游戏。PIPEC_CARD=名字 挑显卡，PIPEC_FLAT=1 关优化
#define VK_NO_PROTOTYPES
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>
static int one(const char *path){
    HMODULE m=LoadLibraryA("vulkan-1.dll");PFN_vkGetInstanceProcAddr gi=(void*)GetProcAddress(m,"vkGetInstanceProcAddr");
#define I(n) PFN_##n n=(void*)gi(in,#n)
    VkInstance in=0;I(vkCreateInstance);VkApplicationInfo ai={VK_STRUCTURE_TYPE_APPLICATION_INFO,.apiVersion=VK_API_VERSION_1_3};VkInstanceCreateInfo ic={VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&ai};if(vkCreateInstance(&ic,0,&in))return 90;
    I(vkEnumeratePhysicalDevices);I(vkGetPhysicalDeviceProperties);I(vkGetPhysicalDeviceFeatures2);I(vkCreateDevice);I(vkCreateDescriptorSetLayout);I(vkCreatePipelineLayout);I(vkCreateShaderModule);I(vkCreateComputePipelines);
    uint32_t n=8;VkPhysicalDevice all[8],p=0;vkEnumeratePhysicalDevices(in,&n,all);const char *want=getenv("PIPEC_CARD");if(!want)want="NVIDIA";for(uint32_t i=0;i<n;i++){VkPhysicalDeviceProperties q;vkGetPhysicalDeviceProperties(all[i],&q);if(strstr(q.deviceName,want))p=all[i];}if(!p)return 91;
    VkPhysicalDeviceVulkan13Features f3={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};VkPhysicalDeviceVulkan12Features f2={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,&f3};VkPhysicalDeviceVulkan11Features f1={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,&f2};VkPhysicalDeviceFeatures2 f={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,&f1};vkGetPhysicalDeviceFeatures2(p,&f);f.features.robustBufferAccess=0;f3.robustImageAccess=0;
    float one_=1;VkDeviceQueueCreateInfo qc={VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueCount=1,.pQueuePriorities=&one_};VkDeviceCreateInfo dc={VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,&f,.queueCreateInfoCount=1,.pQueueCreateInfos=&qc};VkDevice d;if(vkCreateDevice(p,&dc,0,&d))return 92;
    VkDescriptorSetLayoutBinding b[3]={{0,VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,4096,VK_SHADER_STAGE_ALL},{1,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1024,VK_SHADER_STAGE_ALL},{2,VK_DESCRIPTOR_TYPE_SAMPLER,64,VK_SHADER_STAGE_ALL}},a[4];const VkDescriptorBindingFlags u=VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT|VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT|VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT,fl[3]={u,u,u};
    VkDescriptorSetLayoutBindingFlagsCreateInfo bf={VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,0,3,fl};VkDescriptorSetLayoutCreateInfo l1={VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,&bf,VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,3,b};for(uint32_t i=0;i<4;i++)a[i]=(VkDescriptorSetLayoutBinding){i,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,1,VK_SHADER_STAGE_ALL};VkDescriptorSetLayoutCreateInfo l2={VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,0,0,4,a};
    VkDescriptorSetLayout s[2];vkCreateDescriptorSetLayout(d,&l1,0,s);vkCreateDescriptorSetLayout(d,&l2,0,s+1);VkPipelineLayoutCreateInfo pl={VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,.setLayoutCount=2,.pSetLayouts=s};VkPipelineLayout lay;vkCreatePipelineLayout(d,&pl,0,&lay);
    FILE *g=fopen(path,"rb");if(!g)return 93;static uint32_t w[1<<20];size_t z=fread(w,1,sizeof w,g);fclose(g);VkShaderModuleCreateInfo mc={VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,.codeSize=z,.pCode=w};VkShaderModule sm;if(vkCreateShaderModule(d,&mc,0,&sm))return 94;
    uint32_t v[3]={16,16,1};VkSpecializationMapEntry e[3]={{0,0,4},{1,4,4},{2,8,4}};VkSpecializationInfo si={3,e,12,v};VkComputePipelineCreateInfo c={VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,.flags=getenv("PIPEC_FLAT")?VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT:0,.stage={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,0,0,VK_SHADER_STAGE_COMPUTE_BIT,sm,"main",&si},.layout=lay};VkPipeline o=0;VkResult r=vkCreateComputePipelines(d,0,1,&c,0,&o);return r?95:o?0:96;
}
static LONG WINAPI fell(EXCEPTION_POINTERS *e){if(e->ExceptionRecord->ExceptionCode!=EXCEPTION_ACCESS_VIOLATION&&e->ExceptionRecord->ExceptionCode!=EXCEPTION_STACK_OVERFLOW)return EXCEPTION_CONTINUE_SEARCH;char n[MAX_PATH]="?";HMODULE m=0;GetModuleHandleExA(6,(char*)e->ExceptionRecord->ExceptionAddress,&m);GetModuleFileNameA(m,n,MAX_PATH);char *t=strrchr(n,'\\');printf("崩了 %lx %s+0x%llx ",e->ExceptionRecord->ExceptionCode,t?t+1:n,(unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress-(char*)m));fflush(stdout);TerminateProcess(GetCurrentProcess(),99);return 0;}
static DWORD WINAPI big(void *p){return one(p);}
int main(int n,char **v){
    SetConsoleOutputCP(65001);SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    if(n>2&&!strcmp(v[1],"-")){SetUnhandledExceptionFilter(fell);HANDLE t=CreateThread(0,64<<20,big,v[2],STACK_SIZE_PARAM_IS_A_RESERVATION,0);WaitForSingleObject(t,INFINITE);DWORD r;GetExitCodeThread(t,&r);TerminateProcess(GetCurrentProcess(),r);}
    for(int i=1;i<n;i++){char c[2048];snprintf(c,sizeof c,"\"%s\" - \"%s\"",v[0],v[i]);printf("%s ",v[i]);fflush(stdout);STARTUPINFOA s={sizeof s};PROCESS_INFORMATION p;DWORD t=GetTickCount(),r=1;if(!CreateProcessA(0,c,0,0,TRUE,0,0,0,&s,&p)){puts("起不来");continue;}if(WaitForSingleObject(p.hProcess,60000))TerminateProcess(p.hProcess,98);WaitForSingleObject(p.hProcess,5000);GetExitCodeProcess(p.hProcess,&r);printf("%s %lu 毫秒\n",r==0?"编成":r==98?"一分钟没回来":r==99?"":"没成",GetTickCount()-t);if(r&&r<98)printf("   码 %lu\n",r);fflush(stdout);}
    return 0;
}
