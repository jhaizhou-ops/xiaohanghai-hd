// Vulkan 不到 1.3 的手机显卡（骁龙 8 Gen 1、8+ Gen 1 的 Adreno 730，厂商的驱动一直停在 1.1）。mtl.mm 引入，只有 dated 才走到这里。
// 缺的只有两样：dynamic_rendering 换成老式的画布通道；maintenance4 我们没用到，不要。别的 1.2、1.3 功能这类驱动都有，只是要一样一样按扩展要。
// 走查：VK11=1，装作只有 1.1，1.2 以后的函数真的拿走（Mac 上的安卓模拟器、Windows 都行）；再加 NO_EXT=KHR_8bit_storage，装作缺哪样扩展。1.3 的显卡一样也不多走。
static bool dated;static string datedWhy;
// 1.2、1.3 才进核心的函数。显卡只到 1.1 时，按不带尾巴的名字问系统，照样给一个不是空的转手函数，它再去叫驱动，驱动那头是空的，一叫就崩（2026-12-28，荣耀 80 GT）：光看指针空不空看不出来。
// 所以一律从 LATE 这张表按显卡真有的版本取，取不到开机就停。别处不许自己 proc(inst,"vk…") 去取
#define LATE(X) X(2,GetBufferDeviceAddress)X(3,QueueSubmit2)X(2,GetSemaphoreCounterValue)X(2,WaitSemaphores)X(2,ResetQueryPool)X(3,CmdWriteTimestamp2)X(3,CmdPipelineBarrier2)X(3,CmdBeginRendering)X(3,CmdEndRendering)X(3,CmdSetCullMode)X(3,CmdSetFrontFace)X(3,CmdSetPrimitiveTopology)X(3,CmdSetDepthTestEnable)X(3,CmdSetDepthWriteEnable)X(3,CmdSetDepthCompareOp)X(3,CmdSetDepthBiasEnable)
static const char *const NEWER[]={"CmdDrawIndirectCount","CmdDrawIndexedIndirectCount","CreateRenderPass2","CmdBeginRenderPass2","CmdNextSubpass2","CmdEndRenderPass2","ResetQueryPool","GetSemaphoreCounterValue","WaitSemaphores","SignalSemaphore","GetBufferDeviceAddress","GetBufferOpaqueCaptureAddress","GetDeviceMemoryOpaqueCaptureAddress","GetPhysicalDeviceToolProperties","CreatePrivateDataSlot","DestroyPrivateDataSlot","SetPrivateData","GetPrivateData","CmdSetEvent2","CmdResetEvent2","CmdWaitEvents2","CmdPipelineBarrier2","CmdWriteTimestamp2","QueueSubmit2","CmdCopyBuffer2","CmdCopyImage2","CmdCopyBufferToImage2","CmdCopyImageToBuffer2","CmdBlitImage2","CmdResolveImage2","CmdBeginRendering","CmdEndRendering","CmdSetCullMode","CmdSetFrontFace","CmdSetPrimitiveTopology","CmdSetViewportWithCount","CmdSetScissorWithCount","CmdBindVertexBuffers2","CmdSetDepthTestEnable","CmdSetDepthWriteEnable","CmdSetDepthCompareOp","CmdSetDepthBoundsTestEnable","CmdSetStencilTestEnable","CmdSetStencilOp","CmdSetRasterizerDiscardEnable","CmdSetDepthBiasEnable","CmdSetPrimitiveRestartEnable","GetDeviceBufferMemoryRequirements","GetDeviceImageMemoryRequirements","GetDeviceImageSparseMemoryRequirements"};
// 走查 VK11=1：上面这些真的拿走。按设备问，没有；按实例问，给一个空壳，和真手机一样，叫到就写名字、当场崩
static PFN_vkGetInstanceProcAddr realProc;static PFN_vkGetDeviceProcAddr realDp;
static void(*volatile none_)()=nullptr;template<size_t i> static void hollow(){fprintf(stderr,"[显卡] 叫到了 1.1 的驱动没有的 vk%s\n",NEWER[i]);fflush(stderr);none_();}
template<size_t...i> static PFN_vkVoidFunction hollowOf(size_t k,std::index_sequence<i...>){static const PFN_vkVoidFunction f[]={(PFN_vkVoidFunction)hollow<i>...};return f[k];}
static size_t newer(const char *n){size_t k=0;while(k<std::size(NEWER)&&strcmp(n+2,NEWER[k]))k++;return k;}
static PFN_vkVoidFunction VKAPI_CALL oldDp(VkDevice d,const char *n){
 if(newer(n)<std::size(NEWER)||strstr(n,"Rendering")||strstr(n,"DepthBiasEnable"))return 0;auto f=realDp(d,n);const string s=n;if(!f&&s.size()>5&&(s.ends_with("KHR")||s.ends_with("EXT")))if(const string c=s.substr(0,s.size()-3);newer(c.c_str())<std::size(NEWER))f=realDp(d,c.c_str());return f;}      // 1.3 的驱动没单列扩展的，拿核心那个当带尾巴的用
static PFN_vkVoidFunction VKAPI_CALL oldProc(VkInstance i,const char *n){const size_t k=newer(n);if(k<std::size(NEWER))return hollowOf(k,std::make_index_sequence<std::size(NEWER)>());auto f=realProc(i,n);if(!strcmp(n,"vkGetDeviceProcAddr"))realDp=(PFN_vkGetDeviceProcAddr)f,f=(PFN_vkVoidFunction)oldDp;return f;}
extern "C" int gpu_dated(void){return dated;}
// 少不得的扩展。后头是并进哪一版的核心：装作 1.1 时，驱动没单列扩展、但版本够的也算有
struct Extra{const char *n;uint32_t core;};
static const Extra EXTRAS[]={{"VK_KHR_synchronization2",13},{"VK_KHR_timeline_semaphore",12},{"VK_KHR_buffer_device_address",12},{"VK_KHR_shader_float16_int8",12},{"VK_EXT_descriptor_indexing",12},{"VK_EXT_scalar_block_layout",12},{"VK_EXT_shader_demote_to_helper_invocation",13},{"VK_KHR_8bit_storage",12},{"VK_KHR_vulkan_memory_model",12},{"VK_KHR_uniform_buffer_standard_layout",12},{"VK_EXT_host_query_reset",12},{"VK_KHR_shader_float_controls",12},{"VK_KHR_spirv_1_4",12},{"VK_EXT_extended_dynamic_state",13},{"VK_KHR_create_renderpass2",12},{"VK_KHR_depth_stencil_resolve",12}};
static const char *const SPARES[]={"VK_KHR_shader_subgroup_extended_types","VK_EXT_pipeline_creation_cache_control","VK_KHR_maintenance3","VK_KHR_storage_buffer_storage_class","VK_KHR_format_feature_flags2"};      // 有就要，没有拉倒
static bool listed(const vector<VkExtensionProperties> &x,const char *n){for(auto &e:x)if(!strcmp(e.extensionName,n))return true;return false;}
static vector<VkExtensionProperties> extrasOf(VkPhysicalDevice g){auto list=(PFN_vkEnumerateDeviceExtensionProperties)proc(inst,"vkEnumerateDeviceExtensionProperties");uint32_t m=0;list(g,0,&m,0);vector<VkExtensionProperties> x(m);list(g,0,&m,x.data());if(const char *no=getenv("NO_EXT"))std::erase_if(x,[&](auto &e){return strstr(no,e.extensionName+3)!=0;});return x;}      // NO_EXT 里点了名的，从单子上就拿掉，谁来问都没有
static string lacking(VkPhysicalDevice g,uint32_t api){const auto x=extrasOf(g);const uint32_t v=VK_API_VERSION_MAJOR(api)*10+VK_API_VERSION_MINOR(api);const char *no=getenv("NO_EXT");string o;for(auto &e:EXTRAS)if((!listed(x,e.n)&&v<e.core)||(no&&strstr(no,e.n+3)))o+=string(" ")+(e.n+3);return o;}
// 每样功能各有各的一张表，填进 1.1、1.2、1.3 那三张总表里，后头的开关照旧只认总表；建设备时再倒回来
struct Asked{
 VkPhysicalDevice16BitStorageFeatures a{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_16BIT_STORAGE_FEATURES};VkPhysicalDevice8BitStorageFeatures b{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_8BIT_STORAGE_FEATURES,&a};VkPhysicalDeviceShaderFloat16Int8Features c{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES,&b};VkPhysicalDeviceDescriptorIndexingFeatures d{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES,&c};
 VkPhysicalDeviceScalarBlockLayoutFeatures e{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SCALAR_BLOCK_LAYOUT_FEATURES,&d};VkPhysicalDeviceUniformBufferStandardLayoutFeatures f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFORM_BUFFER_STANDARD_LAYOUT_FEATURES,&e};VkPhysicalDeviceBufferDeviceAddressFeatures g{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES,&f};VkPhysicalDeviceTimelineSemaphoreFeatures h{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES,&g};
 VkPhysicalDeviceHostQueryResetFeatures i{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_HOST_QUERY_RESET_FEATURES,&h};VkPhysicalDeviceVulkanMemoryModelFeatures j{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_MEMORY_MODEL_FEATURES,&i};VkPhysicalDeviceSynchronization2Features k{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES,&j};VkPhysicalDeviceShaderDemoteToHelperInvocationFeatures l{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_DEMOTE_TO_HELPER_INVOCATION_FEATURES,&k};
 VkPhysicalDeviceExtendedDynamicStateFeaturesEXT m{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT,&l};void *top=&m;VkPhysicalDeviceShaderSubgroupExtendedTypesFeatures n{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_EXTENDED_TYPES_FEATURES};VkPhysicalDevicePipelineCreationCacheControlFeatures o{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_CREATION_CACHE_CONTROL_FEATURES};
 Asked()=default;Asked(const Asked&)=delete;
 void chain(bool sub,bool cache){if(sub)n.pNext=top,top=&n;if(cache)o.pNext=top,top=&o;}      // 扩展没有的，那张表不许递
 #define BOTH(X) X(f1,a,storageBuffer16BitAccess)X(f2,b,storageBuffer8BitAccess)X(f2,c,shaderFloat16)X(f2,c,shaderInt8)X(f2,d,runtimeDescriptorArray)X(f2,d,descriptorBindingPartiallyBound)X(f2,d,descriptorBindingSampledImageUpdateAfterBind)X(f2,d,descriptorBindingStorageImageUpdateAfterBind)X(f2,d,descriptorBindingUpdateUnusedWhilePending)X(f2,d,shaderSampledImageArrayNonUniformIndexing)X(f2,e,scalarBlockLayout)X(f2,f,uniformBufferStandardLayout)X(f2,g,bufferDeviceAddress)X(f2,h,timelineSemaphore)X(f2,i,hostQueryReset)X(f2,j,vulkanMemoryModel)X(f2,j,vulkanMemoryModelDeviceScope)X(f2,n,shaderSubgroupExtendedTypes)X(f3,k,synchronization2)X(f3,l,shaderDemoteToHelperInvocation)X(f3,o,pipelineCreationCacheControl)
 void out(VkPhysicalDeviceVulkan11Features &f1,VkPhysicalDeviceVulkan12Features &f2,VkPhysicalDeviceVulkan13Features &f3){      // 问来的 → 总表
  #define X(t,s,q) t.q=s.q;
  BOTH(X)
  #undef X
  f2.descriptorIndexing=1;}
 void in(const VkPhysicalDeviceVulkan11Features &f1,const VkPhysicalDeviceVulkan12Features &f2,const VkPhysicalDeviceVulkan13Features &f3){      // 总表 → 要的
  #define X(t,s,q) s.q=t.q;
  BOTH(X)
  #undef X
  m.extendedDynamicState=1;}
 #undef BOTH
};
// 问这块显卡有什么：不管新旧，答案都在三张总表里
static void featuresOf(VkPhysicalDevice g,VkPhysicalDeviceFeatures2 &f0,VkPhysicalDeviceVulkan11Features &f1,VkPhysicalDeviceVulkan12Features &f2,VkPhysicalDeviceVulkan13Features &f3){
 const auto x=extrasOf(g);Asked a;a.chain(listed(x,SPARES[0]),listed(x,SPARES[1]));VkPhysicalDeviceFeatures2 q{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,a.top};((PFN_vkGetPhysicalDeviceFeatures2)proc(inst,"vkGetPhysicalDeviceFeatures2"))(g,&q);f0.features=q.features;a.out(f1,f2,f3);if(!a.m.extendedDynamicState)f3.synchronization2=0,fprintf(stderr,"[显卡] 列了 extended_dynamic_state，功能却没有\n");}
// 着色器是照 SPIR-V 1.5 出的，1.1 的显卡最多认到 1.4：版本号改掉，1.5 才并进去的几样写明是扩展。指令一条不动
static void lower(vector<uint32_t> &c){
 if(c.size()<6||c[1]<=0x10400)return;c[1]=0x10400;static const struct{uint32_t cap;const char *n;} E[]={{4448,"SPV_KHR_8bit_storage"},{5302,"SPV_EXT_descriptor_indexing"},{5307,"SPV_EXT_descriptor_indexing"},{5308,"SPV_EXT_descriptor_indexing"},{5309,"SPV_EXT_descriptor_indexing"},{5310,"SPV_EXT_descriptor_indexing"},{5345,"SPV_KHR_vulkan_memory_model"},{5347,"SPV_KHR_physical_storage_buffer"}};
 std::set<string> want;size_t at=5;for(;at<c.size()&&(c[at]&0xffff)==17;at+=c[at]>>16)for(auto &e:E)if(c[at+1]==e.cap)want.insert(e.n);
 for(size_t i=at;i<c.size()&&(c[i]&0xffff)==10;i+=c[i]>>16)want.erase((const char*)&c[i+1]);      // 已经写明的
 vector<uint32_t> add;for(auto &n:want){const uint32_t w=1+uint32_t(n.size()/4+1);const size_t k=add.size();add.resize(k+w);add[k]=w<<16|10;memcpy(&add[k+1],n.data(),n.size());}c.insert(c.begin()+at,add.begin(),add.end());}
// ---------- 老式画布通道 ----------
#define OLDFN(X) X(CreateFramebuffer)X(DestroyFramebuffer)X(CmdBeginRenderPass)X(CmdEndRenderPass)
#define X(n) static PFN_vk##n n##_;
OLDFN(X)
#undef X
static PFN_vkCreateRenderPass2 CreateRenderPass2_;static std::mutex laneGate;static std::map<vector<uint32_t>,VkRenderPass> lanes;static std::map<vector<uint64_t>,VkFramebuffer> frames_;
static void oldFns(PFN_vkGetDeviceProcAddr dp){
 #define X(n) n##_=(PFN_vk##n)dp(dev,"vk" #n);if(!n##_)no("驱动没有 vk" #n);
 OLDFN(X)
 #undef X
 CreateRenderPass2_=(PFN_vkCreateRenderPass2)dp(dev,"vkCreateRenderPass2KHR");if(!CreateRenderPass2_)CreateRenderPass2_=(PFN_vkCreateRenderPass2)dp(dev,"vkCreateRenderPass2");if(!CreateRenderPass2_)no("驱动没有 vkCreateRenderPass2");}
struct Lane{struct A{VkFormat f=VK_FORMAT_UNDEFINED;uint32_t n=1;int load=2,store=1,resolve=0;};A c[8],z;int n=0;};      // 几张颜色、一张深度，各是什么格式、几倍采样、怎么读存、合不合成
// 画法和通道只看格式、采样数对不对得上，读存方式不算，所以造画法时随便给一种读存
static VkRenderPass lane(const Lane &l){
 vector<uint32_t> k{uint32_t(l.n)};auto put=[&](const Lane::A &a){for(uint32_t v:{uint32_t(a.f),a.n,uint32_t(a.load),uint32_t(a.store),uint32_t(a.resolve)})k.push_back(v);};for(int i=0;i<l.n;i++)put(l.c[i]);put(l.z);
 Hold h(laneGate);auto &r=lanes[k];if(r)return r;vector<VkAttachmentDescription2> d;VkAttachmentReference2 c[8],cr[8],z,zr;
 auto ref=[](uint32_t i,VkImageAspectFlags a){return VkAttachmentReference2{VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2,0,i,VK_IMAGE_LAYOUT_GENERAL,a};};
 auto one=[&](const Lane::A &a,bool resolved){VkAttachmentDescription2 x{VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2};x.format=a.f;x.samples=resolved?VK_SAMPLE_COUNT_1_BIT:VkSampleCountFlagBits(a.n);x.loadOp=resolved?VK_ATTACHMENT_LOAD_OP_DONT_CARE:VkAttachmentLoadOp(a.load);x.storeOp=resolved?VK_ATTACHMENT_STORE_OP_STORE:VkAttachmentStoreOp(a.store);x.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;x.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;x.initialLayout=x.finalLayout=VK_IMAGE_LAYOUT_GENERAL;d.push_back(x);return uint32_t(d.size()-1);};
 bool any=false;for(int i=0;i<l.n;i++){const bool on=l.c[i].f!=VK_FORMAT_UNDEFINED;c[i]=ref(on?one(l.c[i],false):VK_ATTACHMENT_UNUSED,VK_IMAGE_ASPECT_COLOR_BIT);cr[i]=ref(on&&l.c[i].resolve?one(l.c[i],true):VK_ATTACHMENT_UNUSED,VK_IMAGE_ASPECT_COLOR_BIT);any|=on&&l.c[i].resolve;}
 VkSubpassDescription2 s{VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_2};s.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;s.colorAttachmentCount=l.n;s.pColorAttachments=c;if(any)s.pResolveAttachments=cr;
 VkSubpassDescriptionDepthStencilResolve dr{VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_DEPTH_STENCIL_RESOLVE,0,VK_RESOLVE_MODE_SAMPLE_ZERO_BIT,VK_RESOLVE_MODE_NONE,&zr};if(l.z.f!=VK_FORMAT_UNDEFINED){z=ref(one(l.z,false),VK_IMAGE_ASPECT_DEPTH_BIT);s.pDepthStencilAttachment=&z;if(l.z.resolve){zr=ref(one(l.z,true),VK_IMAGE_ASPECT_DEPTH_BIT);s.pNext=&dr;}}
 VkRenderPassCreateInfo2 p{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2};p.attachmentCount=uint32_t(d.size());p.pAttachments=d.data();p.subpassCount=1;p.pSubpasses=&s;OK(CreateRenderPass2_(dev,&p,0,&r));return r;}
static VkFramebuffer frame_(VkRenderPass p,const vector<VkImageView> &v,uint32_t w,uint32_t h){
 vector<uint64_t> k{(uint64_t)p,uint64_t(w)<<32|h};for(auto x:v)k.push_back((uint64_t)x);Hold g(laneGate);auto &f=frames_[k];if(!f){VkFramebufferCreateInfo c{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,0,0,p,uint32_t(v.size()),v.data(),w,h,1};OK(CreateFramebuffer_(dev,&c,0,&f));}return f;}
// 画布的视图要还了：拿它搭过的框一起拆。视图是等用到它的活都做完才还的，所以框也没人在用
static void unframe(VkImageView v){Hold g(laneGate);for(auto i=frames_.begin();i!=frames_.end();){bool in=false;for(size_t k=2;k<i->first.size();k++)in|=i->first[k]==(uint64_t)v;if(in)DestroyFramebuffer_(dev,i->second,0),i=frames_.erase(i);else ++i;}}
// 照新写法那份说明开老式通道：at 是颜色，dz 是深度，格式从 cf、zf 来
static void enter(VkCommandBuffer c,const VkRenderingInfo &r,const VkFormat *cf,const uint32_t *cn,VkFormat zf,uint32_t zn){
 Lane l;l.n=int(r.colorAttachmentCount);vector<VkImageView> v;vector<VkClearValue> cl;auto add=[&](const VkRenderingAttachmentInfo &a,VkFormat f,uint32_t n,Lane::A &o){o.f=f;o.n=n;o.load=a.loadOp;o.store=a.storeOp;o.resolve=a.resolveMode!=VK_RESOLVE_MODE_NONE;v.push_back(a.imageView);cl.push_back(a.clearValue);if(o.resolve)v.push_back(a.resolveImageView),cl.push_back({});};
 for(int i=0;i<l.n;i++)if(r.pColorAttachments[i].imageView)add(r.pColorAttachments[i],cf[i],cn[i],l.c[i]);if(r.pDepthAttachment&&r.pDepthAttachment->imageView)add(*r.pDepthAttachment,zf,zn,l.z);
 const VkRenderPass p=lane(l);const VkExtent2D e=r.renderArea.extent;VkRenderPassBeginInfo b{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,0,p,frame_(p,v,e.width,e.height),r.renderArea,uint32_t(cl.size()),cl.data()};CmdBeginRenderPass_(c,&b,VK_SUBPASS_CONTENTS_INLINE);}
