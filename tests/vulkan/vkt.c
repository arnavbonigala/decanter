#define WIN32_LEAN_AND_MEAN
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include <vulkan/vulkan.h>
#include "shaders.h"

void* memset(void* d, int c, size_t n) { unsigned char* p = d; while (n--) *p++ = (unsigned char)c; return d; }
void* memcpy(void* d, const void* s, size_t n) { unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }

enum { W = 64, H = 64, N = 256 };
static VkInstance inst;
static VkPhysicalDevice pd;
static VkDevice dev;
static VkQueue q;
static uint32_t qf;
static VkCommandPool pool;
static VkCommandBuffer cb;
static VkPhysicalDeviceMemoryProperties memp;
static char info[8192];
static int info_n;
static PFN_vkCmdSetDepthBias p_vkCmdSetDepthBias;
static PFN_vkCmdDraw p_vkCmdDraw;

static void log_line(const char* s) {
    DWORD n;
    HANDLE f = CreateFileA("vkt.log", FILE_APPEND_DATA, 0, NULL, OPEN_ALWAYS, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    WriteFile(f, s, lstrlenA(s), &n, NULL);
    WriteFile(f, "\r\n", 2, &n, NULL);
    CloseHandle(f);
}
static void save(const char* name, const void* data, DWORD len) {
    char path[64];
    lstrcpyA(path, name);
    lstrcatA(path, ".bin");
    HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    DWORD n;
    if (f != INVALID_HANDLE_VALUE) { WriteFile(f, data, len, &n, NULL); CloseHandle(f); }
    log_line(name);
}
static void I(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    info_n += wvsprintfA(info + info_n, fmt, ap);
    va_end(ap);
    info[info_n++] = '\n';
}
static void check(const char* what, VkResult r) {
    if (r == VK_SUCCESS) return;
    char m[128];
    wsprintfA(m, "%s failed %d", what, (int)r);
    log_line(m);
    I("%s", m);
}

static uint32_t mem_type(uint32_t bits, VkMemoryPropertyFlags want) {
    for (uint32_t i = 0; i < memp.memoryTypeCount; i++)
        if ((bits & (1u << i)) && (memp.memoryTypes[i].propertyFlags & want) == want) return i;
    return 0;
}
typedef struct { VkBuffer b; VkDeviceMemory m; void* p; } buf;
static buf make_buffer(VkDeviceSize size, VkBufferUsageFlags usage) {
    buf r = { 0 };
    VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, NULL, 0, size, usage, VK_SHARING_MODE_EXCLUSIVE };
    check("vkCreateBuffer", vkCreateBuffer(dev, &bi, NULL, &r.b));
    VkMemoryRequirements mr;
    vkGetBufferMemoryRequirements(dev, r.b, &mr);
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, NULL, mr.size,
                                mem_type(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) };
    check("vkAllocateMemory", vkAllocateMemory(dev, &ai, NULL, &r.m));
    vkBindBufferMemory(dev, r.b, r.m, 0);
    vkMapMemory(dev, r.m, 0, VK_WHOLE_SIZE, 0, &r.p);
    return r;
}
typedef struct { VkImage i; VkDeviceMemory m; VkImageView v; } img;
static img make_image(VkFormat fmt, VkImageUsageFlags usage, VkImageAspectFlags aspect) {
    img r = { 0 };
    VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = fmt;
    ii.extent = (VkExtent3D){ W, H, 1 };
    ii.mipLevels = 1;
    ii.arrayLayers = 1;
    ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.tiling = VK_IMAGE_TILING_OPTIMAL;
    ii.usage = usage;
    check("vkCreateImage", vkCreateImage(dev, &ii, NULL, &r.i));
    VkMemoryRequirements mr;
    vkGetImageMemoryRequirements(dev, r.i, &mr);
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, NULL, mr.size, mem_type(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) };
    check("vkAllocateMemory", vkAllocateMemory(dev, &ai, NULL, &r.m));
    vkBindImageMemory(dev, r.i, r.m, 0);
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, NULL, 0, r.i, VK_IMAGE_VIEW_TYPE_2D, fmt };
    vi.subresourceRange = (VkImageSubresourceRange){ aspect, 0, 1, 0, 1 };
    check("vkCreateImageView", vkCreateImageView(dev, &vi, NULL, &r.v));
    return r;
}
static void begin(void) {
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, NULL, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
    vkResetCommandBuffer(cb, 0);
    vkBeginCommandBuffer(cb, &bi);
}
static void submit(void) {
    vkEndCommandBuffer(cb);
    VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO };
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cb;
    check("vkQueueSubmit", vkQueueSubmit(q, 1, &si, VK_NULL_HANDLE));
    vkQueueWaitIdle(q);
}
static void barrier(VkImage i, VkImageAspectFlags aspect, VkImageLayout from, VkImageLayout to) {
    VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
    b.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
    b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    b.oldLayout = from;
    b.newLayout = to;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = i;
    b.subresourceRange = (VkImageSubresourceRange){ aspect, 0, 1, 0, 1 };
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, NULL, 0, NULL, 1, &b);
}
static void dump_image(const char* name, VkImage i, VkImageLayout layout, uint32_t bpp) {
    buf rb = make_buffer(W * H * bpp, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    begin();
    barrier(i, VK_IMAGE_ASPECT_COLOR_BIT, layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    VkBufferImageCopy r = { 0, 0, 0, { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, { 0, 0, 0 }, { W, H, 1 } };
    vkCmdCopyImageToBuffer(cb, i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.b, 1, &r);
    submit();
    save(name, rb.p, W * H * bpp);
    vkDestroyBuffer(dev, rb.b, NULL);
    vkFreeMemory(dev, rb.m, NULL);
}
static VkShaderModule shader(const unsigned char* code, unsigned int len) {
    VkShaderModuleCreateInfo ci = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, NULL, 0, len, (const uint32_t*)code };
    VkShaderModule m = VK_NULL_HANDLE;
    check("vkCreateShaderModule", vkCreateShaderModule(dev, &ci, NULL, &m));
    return m;
}

static int dbg_calls;
static VkBool32 VKAPI_CALL dbg(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT type, const VkDebugUtilsMessengerCallbackDataEXT* d, void* user) {
    if (d->pMessageIdName && !lstrcmpA(d->pMessageIdName, "y0test")) {
        dbg_calls++;
        I("debug callback sev %x type %x id %d user %x msg %s", (UINT)sev, (UINT)type, d->messageIdNumber, (UINT)(UINT_PTR)user, d->pMessage);
    }
    return VK_FALSE;
}

static int has_ext(const VkExtensionProperties* e, uint32_t n, const char* name) {
    for (uint32_t i = 0; i < n; i++) if (!lstrcmpA(e[i].extensionName, name)) return 1;
    return 0;
}

static void init(void) {
    uint32_t n = 0;
    vkEnumerateInstanceExtensionProperties(NULL, &n, NULL);
    static VkExtensionProperties ext[256];
    if (n > 256) n = 256;
    vkEnumerateInstanceExtensionProperties(NULL, &n, ext);
    I("instance ext: win32_surface %d surface %d debug_utils %d metal_surface %d portability_enumeration %d",
      has_ext(ext, n, "VK_KHR_win32_surface"), has_ext(ext, n, "VK_KHR_surface"), has_ext(ext, n, "VK_EXT_debug_utils"),
      has_ext(ext, n, "VK_EXT_metal_surface"), has_ext(ext, n, "VK_KHR_portability_enumeration"));
    uint32_t one = 1;
    VkExtensionProperties first;
    I("incomplete enumeration %d count %u", (int)vkEnumerateInstanceExtensionProperties(NULL, &one, &first), one);

    VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO, NULL, "vkt", 1, "vkt", 1, VK_API_VERSION_1_1 };
    const char* exts[] = { "VK_KHR_surface", "VK_KHR_win32_surface", "VK_EXT_debug_utils", "VK_KHR_portability_enumeration" };
    int port = has_ext(ext, n, "VK_KHR_portability_enumeration");
    VkDebugUtilsMessengerCreateInfoEXT mi = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT };
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mi.pfnUserCallback = dbg;
    mi.pUserData = (void*)0x1234;
    VkInstanceCreateInfo ci = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &mi, port ? VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR : 0, &app, 0, NULL, 3 + port, exts };
    check("vkCreateInstance", vkCreateInstance(&ci, NULL, &inst));
    I("gipa: bogus %d win32 %d create_instance %d", vkGetInstanceProcAddr(inst, "vkBogusFunction") != NULL,
      vkGetInstanceProcAddr(inst, "vkCreateWin32SurfaceKHR") != NULL, vkGetInstanceProcAddr(NULL, "vkCreateInstance") != NULL);

    PFN_vkCreateDebugUtilsMessengerEXT p_vkCreateDebugUtilsMessengerEXT = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT");
    PFN_vkSubmitDebugUtilsMessageEXT p_vkSubmitDebugUtilsMessageEXT = (PFN_vkSubmitDebugUtilsMessageEXT)vkGetInstanceProcAddr(inst, "vkSubmitDebugUtilsMessageEXT");
    PFN_vkDestroyDebugUtilsMessengerEXT p_vkDestroyDebugUtilsMessengerEXT = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkDestroyDebugUtilsMessengerEXT");
    mi.pNext = NULL;
    mi.pUserData = (void*)0x5678;
    VkDebugUtilsMessengerEXT msgr = VK_NULL_HANDLE;
    check("vkCreateDebugUtilsMessengerEXT", p_vkCreateDebugUtilsMessengerEXT(inst, &mi, NULL, &msgr));
    VkDebugUtilsMessengerCallbackDataEXT md = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT };
    md.pMessageIdName = "y0test";
    md.messageIdNumber = 42;
    md.pMessage = "hello from the guest";
    p_vkSubmitDebugUtilsMessageEXT(inst, VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT, &md);
    p_vkDestroyDebugUtilsMessengerEXT(inst, msgr, NULL);
    I("debug callbacks %d", dbg_calls);

    VkPhysicalDevice pds[8];
    n = 8;
    check("vkEnumeratePhysicalDevices", vkEnumeratePhysicalDevices(inst, &n, pds));
    pd = pds[0];
    for (uint32_t i = 0; i < n; i++) {
        VkPhysicalDeviceProperties pp;
        vkGetPhysicalDeviceProperties(pds[i], &pp);
        if (pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU || pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) { pd = pds[i]; break; }
    }
    VkPhysicalDeviceProperties pp;
    vkGetPhysicalDeviceProperties(pd, &pp);
    I("api major %u", VK_API_VERSION_MAJOR(pp.apiVersion));
    vkGetPhysicalDeviceMemoryProperties(pd, &memp);
    VkQueueFamilyProperties qp[16];
    n = 16;
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &n, qp);
    for (qf = 0; qf < n; qf++) if ((qp[qf].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) == (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) break;
    n = 256;
    static VkExtensionProperties dext[256];
    vkEnumerateDeviceExtensionProperties(pd, NULL, &n, dext);
    I("device ext: swapchain %d portability_subset %d", has_ext(dext, n, "VK_KHR_swapchain"), has_ext(dext, n, "VK_KHR_portability_subset"));
    float prio = 1.0f;
    VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, NULL, 0, qf, 1, &prio };
    const char* dexts[] = { "VK_KHR_swapchain" };
    VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, NULL, 0, 1, &qi, 0, NULL, 1, dexts, NULL };
    check("vkCreateDevice", vkCreateDevice(pd, &di, NULL, &dev));
    vkGetDeviceQueue(dev, qf, 0, &q);
    p_vkCmdSetDepthBias = (PFN_vkCmdSetDepthBias)vkGetDeviceProcAddr(dev, "vkCmdSetDepthBias");
    p_vkCmdDraw = (PFN_vkCmdDraw)vkGetDeviceProcAddr(dev, "vkCmdDraw");
    I("gdpa: draw %d bogus %d instance_fn %d", p_vkCmdDraw != NULL, vkGetDeviceProcAddr(dev, "vkBogusFunction") != NULL,
      vkGetDeviceProcAddr(dev, "vkEnumeratePhysicalDevices") != NULL);
    VkCommandPoolCreateInfo pci = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, NULL, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, qf };
    vkCreateCommandPool(dev, &pci, NULL, &pool);
    VkCommandBufferAllocateInfo cai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, NULL, pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1 };
    vkAllocateCommandBuffers(dev, &cai, &cb);
}

static void test_clear(void) {
    img t = make_image(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    begin();
    barrier(t.i, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkClearColorValue cv = { { 0.25f, 0.5f, 0.75f, 1.0f } };
    VkImageSubresourceRange all = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    vkCmdClearColorImage(cb, t.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &cv, 1, &all);
    submit();
    dump_image("clear", t.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 4);
}

typedef struct { float x, y, z, w, r, g, b, a; } vtx;
static void test_draw(void) {
    img color = make_image(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    img depth = make_image(VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
    VkAttachmentDescription at[2] = {
        { 0, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_LOAD_OP_DONT_CARE,
          VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL },
        { 0, VK_FORMAT_D32_SFLOAT, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_ATTACHMENT_LOAD_OP_DONT_CARE,
          VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL } };
    VkAttachmentReference cr = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL }, dr = { 1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
    VkSubpassDescription sp = { 0, VK_PIPELINE_BIND_POINT_GRAPHICS, 0, NULL, 1, &cr, NULL, &dr };
    VkRenderPassCreateInfo rpi = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, NULL, 0, 2, at, 1, &sp };
    VkRenderPass rp;
    check("vkCreateRenderPass", vkCreateRenderPass(dev, &rpi, NULL, &rp));
    VkImageView views[2] = { color.v, depth.v };
    VkFramebufferCreateInfo fi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, NULL, 0, rp, 2, views, W, H, 1 };
    VkFramebuffer fb;
    check("vkCreateFramebuffer", vkCreateFramebuffer(dev, &fi, NULL, &fb));
    VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    VkPipelineLayout pl;
    vkCreatePipelineLayout(dev, &pli, NULL, &pl);

    VkShaderModule vs = shader(tri_vert_spv, tri_vert_spv_len), fs = shader(tri_frag_spv, tri_frag_spv_len);
    VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main" },
                                              { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main" } };
    VkVertexInputBindingDescription vb = { 0, sizeof(vtx), VK_VERTEX_INPUT_RATE_VERTEX };
    VkVertexInputAttributeDescription va[2] = { { 0, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 16 } };
    VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO, NULL, 0, 1, &vb, 2, va };
    VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, NULL, 0, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, NULL, 0, 1, NULL, 1, NULL };
    VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, NULL, 0, VK_SAMPLE_COUNT_1_BIT };
    VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
    VkPipelineColorBlendAttachmentState ba = { VK_TRUE, VK_BLEND_FACTOR_CONSTANT_COLOR, VK_BLEND_FACTOR_ZERO, VK_BLEND_OP_ADD,
                                               VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ZERO, VK_BLEND_OP_ADD, 0xf };
    VkPipelineColorBlendStateCreateInfo cbs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, NULL, 0, VK_FALSE, VK_LOGIC_OP_COPY, 1, &ba };
    VkDynamicState dyn[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_BLEND_CONSTANTS, VK_DYNAMIC_STATE_DEPTH_BIAS, VK_DYNAMIC_STATE_LINE_WIDTH };
    VkPipelineDynamicStateCreateInfo dsi = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, NULL, 0, 5, dyn };
    VkGraphicsPipelineCreateInfo gi = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, NULL, 0, 2, st, &vi, &ia, NULL, &vp, &rs, &ms, &ds, &cbs, &dsi, pl, rp, 0 };
    VkPipeline tri, dep;
    check("vkCreateGraphicsPipelines tri", vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gi, NULL, &tri));
    rs.depthBiasEnable = VK_TRUE;
    ds.depthTestEnable = VK_TRUE;
    ds.depthWriteEnable = VK_TRUE;
    ds.depthCompareOp = VK_COMPARE_OP_LESS;
    ba.blendEnable = VK_FALSE;
    check("vkCreateGraphicsPipelines dep", vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gi, NULL, &dep));

    buf vbuf = make_buffer(sizeof(vtx) * 32, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    vtx* v = vbuf.p;
    vtx tv[3] = { { -0.8f, 0.8f, 0, 1, 1, 0, 0, 1 }, { 0.8f, 0.8f, 0, 1, 0, 1, 0, 1 }, { 0.0f, -0.7f, 0, 1, 0, 0, 1, 1 } };
    memcpy(v, tv, sizeof tv);
    float quads[3][4] = { { -1, 1, 1, 0 }, { 0, 1, 0, 1 }, { -1, 0, 0, 0 } };
    for (int k = 0; k < 3; k++) {
        float x0 = quads[k][0], x1 = quads[k][1];
        float px[6] = { x0, x1, x0, x0, x1, x1 }, py[6] = { -1, -1, 1, 1, -1, 1 };
        for (int j = 0; j < 6; j++) v[3 + 6 * k + j] = (vtx){ px[j], py[j], 0.5f, 1, quads[k][2], quads[k][3], k == 2, 1 };
    }

    VkClearValue clr[2];
    clr[0].color = (VkClearColorValue){ { 0.0f, 0.0f, 0.0f, 1.0f } };
    clr[1].depthStencil = (VkClearDepthStencilValue){ 1.0f, 0 };
    VkRenderPassBeginInfo rbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, NULL, rp, fb, { { 0, 0 }, { W, H } }, 2, clr };
    VkViewport view = { 0, 0, W, H, 0, 1 };
    VkRect2D sc = { { 0, 0 }, { W, H } };
    VkDeviceSize off = 0;
    float bc[4] = { 1.0f, 0.5f, 0.25f, 1.0f };

    begin();
    vkCmdBeginRenderPass(cb, &rbi, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, tri);
    vkCmdSetViewport(cb, 0, 1, &view);
    vkCmdSetScissor(cb, 0, 1, &sc);
    vkCmdSetBlendConstants(cb, bc);
    vkCmdSetLineWidth(cb, 1.0f);
    vkCmdSetDepthBias(cb, 0.0f, 0.0f, 0.0f);
    vkCmdBindVertexBuffers(cb, 0, 1, &vbuf.b, &off);
    vkCmdDraw(cb, 3, 1, 0, 0);
    vkCmdEndRenderPass(cb);
    submit();
    dump_image("triangle", color.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 4);

    begin();
    vkCmdBeginRenderPass(cb, &rbi, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, dep);
    vkCmdSetViewport(cb, 0, 1, &view);
    vkCmdSetScissor(cb, 0, 1, &sc);
    vkCmdSetBlendConstants(cb, bc);
    vkCmdSetLineWidth(cb, 1.0f);
    vkCmdBindVertexBuffers(cb, 0, 1, &vbuf.b, &off);
    vkCmdSetDepthBias(cb, 0.0f, 0.0f, 0.0f);
    vkCmdDraw(cb, 6, 1, 3, 0);
    p_vkCmdSetDepthBias(cb, -100.0f, 0.0f, 0.0f);
    p_vkCmdDraw(cb, 6, 1, 9, 0);
    vkCmdSetDepthBias(cb, 100.0f, 0.0f, 0.0f);
    vkCmdDraw(cb, 6, 1, 15, 0);
    vkCmdEndRenderPass(cb);
    submit();
    dump_image("depth_bias", color.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 4);
}

static void test_compute(void) {
    VkDescriptorSetLayoutBinding b[2] = { { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT },
                                          { 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT } };
    VkDescriptorSetLayoutCreateInfo li = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0, 2, b };
    VkDescriptorSetLayout dsl;
    check("vkCreateDescriptorSetLayout", vkCreateDescriptorSetLayout(dev, &li, NULL, &dsl));
    VkPushConstantRange pcr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, 4 };
    VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, 1, &dsl, 1, &pcr };
    VkPipelineLayout pl;
    vkCreatePipelineLayout(dev, &pli, NULL, &pl);
    VkComputePipelineCreateInfo ci = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO };
    ci.stage = (VkPipelineShaderStageCreateInfo){ VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, VK_SHADER_STAGE_COMPUTE_BIT,
                                                  shader(scale_comp_spv, scale_comp_spv_len), "main" };
    ci.layout = pl;
    VkPipeline p;
    check("vkCreateComputePipelines", vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &ci, NULL, &p));
    VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2 };
    VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0, 1, 1, &ps };
    VkDescriptorPool dp;
    vkCreateDescriptorPool(dev, &dpi, NULL, &dp);
    VkDescriptorSetAllocateInfo ai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL, dp, 1, &dsl };
    VkDescriptorSet set;
    check("vkAllocateDescriptorSets", vkAllocateDescriptorSets(dev, &ai, &set));
    buf in = make_buffer(N * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT), out = make_buffer(N * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    for (int i = 0; i < N; i++) ((float*)in.p)[i] = (float)i * 0.5f;
    VkDescriptorBufferInfo bi[2] = { { in.b, 0, VK_WHOLE_SIZE }, { out.b, 0, VK_WHOLE_SIZE } };
    VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, set, 0, 0, 2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, NULL, bi };
    vkUpdateDescriptorSets(dev, 1, &w, 0, NULL);
    float k = 3.0f;
    begin();
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, p);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &set, 0, NULL);
    vkCmdPushConstants(cb, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 4, &k);
    vkCmdDispatch(cb, N / 64, 1, 1);
    VkMemoryBarrier mb = { VK_STRUCTURE_TYPE_MEMORY_BARRIER, NULL, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT };
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
    submit();
    save("compute", out.p, N * 4);
}

static void test_swapchain(void) {
    WNDCLASSA wc = { 0 };
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "vkt";
    RegisterClassA(&wc);
    RECT rc = { 0, 0, W, H };
    AdjustWindowRect(&rc, WS_POPUP, FALSE);
    HWND hwnd = CreateWindowExA(0, "vkt", "vkt", WS_POPUP, 0, 0, rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, wc.hInstance, NULL);
    ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    PFN_vkCreateWin32SurfaceKHR p_vkCreateWin32SurfaceKHR = (PFN_vkCreateWin32SurfaceKHR)vkGetInstanceProcAddr(inst, "vkCreateWin32SurfaceKHR");
    PFN_vkGetPhysicalDeviceWin32PresentationSupportKHR p_vkGetPhysicalDeviceWin32PresentationSupportKHR =
        (PFN_vkGetPhysicalDeviceWin32PresentationSupportKHR)vkGetInstanceProcAddr(inst, "vkGetPhysicalDeviceWin32PresentationSupportKHR");
    I("win32 presentation support %d", p_vkGetPhysicalDeviceWin32PresentationSupportKHR(pd, qf));
    VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR, NULL, 0, wc.hInstance, hwnd };
    VkSurfaceKHR surf;
    VkResult r = p_vkCreateWin32SurfaceKHR(inst, &si, NULL, &surf);
    check("vkCreateWin32SurfaceKHR", r);
    if (r) return;
    VkBool32 sup = 0;
    vkGetPhysicalDeviceSurfaceSupportKHR(pd, qf, surf, &sup);
    VkSurfaceCapabilitiesKHR caps;
    check("vkGetPhysicalDeviceSurfaceCapabilitiesKHR", vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &caps));
    I("surface support %d extent %ux%u usage transfer %d", sup, caps.currentExtent.width, caps.currentExtent.height,
      (caps.supportedUsageFlags & (VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)) == (VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT));
    uint32_t n = 64;
    VkSurfaceFormatKHR fmts[64];
    vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, fmts);
    int bgra = 0;
    for (uint32_t i = 0; i < n; i++) bgra |= fmts[i].format == VK_FORMAT_B8G8R8A8_UNORM && fmts[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    I("surface bgra8 %d", bgra);
    VkSwapchainCreateInfoKHR sci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
    sci.surface = surf;
    sci.minImageCount = caps.minImageCount < 2 ? 2 : caps.minImageCount;
    sci.imageFormat = VK_FORMAT_B8G8R8A8_UNORM;
    sci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    sci.imageExtent = (VkExtent2D){ W, H };
    sci.imageArrayLayers = 1;
    sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    sci.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    sci.compositeAlpha = (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR : (VkCompositeAlphaFlagBitsKHR)caps.supportedCompositeAlpha;
    sci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    sci.clipped = VK_TRUE;
    VkSwapchainKHR sw;
    r = vkCreateSwapchainKHR(dev, &sci, NULL, &sw);
    check("vkCreateSwapchainKHR", r);
    if (r) return;
    VkImage imgs[8];
    n = 8;
    vkGetSwapchainImagesKHR(dev, sw, &n, imgs);
    VkSemaphoreCreateInfo semi = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    VkSemaphore acq, done;
    vkCreateSemaphore(dev, &semi, NULL, &acq);
    vkCreateSemaphore(dev, &semi, NULL, &done);
    buf rb = make_buffer(W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    uint32_t idx = 0;
    check("vkAcquireNextImageKHR", vkAcquireNextImageKHR(dev, sw, UINT64_MAX, acq, VK_NULL_HANDLE, &idx));
    begin();
    barrier(imgs[idx], VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkClearColorValue cv = { { 0.2f, 0.4f, 0.6f, 1.0f } };
    VkImageSubresourceRange all = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    vkCmdClearColorImage(cb, imgs[idx], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &cv, 1, &all);
    barrier(imgs[idx], VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    VkBufferImageCopy cr = { 0, 0, 0, { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, { 0, 0, 0 }, { W, H, 1 } };
    vkCmdCopyImageToBuffer(cb, imgs[idx], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.b, 1, &cr);
    barrier(imgs[idx], VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    vkEndCommandBuffer(cb);
    VkPipelineStageFlags ws = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
    VkSubmitInfo sub = { VK_STRUCTURE_TYPE_SUBMIT_INFO, NULL, 1, &acq, &ws, 1, &cb, 1, &done };
    check("vkQueueSubmit", vkQueueSubmit(q, 1, &sub, VK_NULL_HANDLE));
    VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, NULL, 1, &done, 1, &sw, &idx, NULL };
    r = vkQueuePresentKHR(q, &pi);
    I("present %d", (int)r);
    vkQueueWaitIdle(q);
    save("swapchain", rb.p, W * H * 4);
    vkDeviceWaitIdle(dev);
    vkDestroySwapchainKHR(dev, sw, NULL);
    vkDestroySurfaceKHR(inst, surf, NULL);
    DestroyWindow(hwnd);
}

void start(void) {
    DeleteFileA("vkt.log");
    init();
    if (dev) {
        test_clear();
        test_draw();
        test_compute();
        test_swapchain();
        vkDeviceWaitIdle(dev);
        vkDestroyDevice(dev, NULL);
    }
    vkDestroyInstance(inst, NULL);
    save("info", info, info_n);
    log_line("done");
    ExitProcess(0);
}
