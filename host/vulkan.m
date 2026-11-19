#import <QuartzCore/CAMetalLayer.h>
#import <Metal/Metal.h>
#include "host.h"
#include <dlfcn.h>
#include <string.h>
#include <pthread.h>
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_METAL_EXT
#include <vulkan/vulkan.h>

__thread y0_ctx* y0vk_ctx;
static void* lib;
static VkInstance last_inst;
static VkDevice last_dev;
static PFN_vkGetInstanceProcAddr gipa;
static PFN_vkGetDeviceProcAddr gdpa;
y0_hostfn y0_host_impl(const char* dll, const char* name);
void* y0_metal_layer(uint64_t hwnd);

static void load(void) {
    const char* env = getenv("Y0_MOLTENVK");
    const char* paths[] = { env ? env : "libMoltenVK.dylib", "/opt/homebrew/lib/libMoltenVK.dylib", "/usr/local/lib/libMoltenVK.dylib" };
    for (int i = 0; i < 3 && !lib; i++) lib = dlopen(paths[i], RTLD_NOW | RTLD_LOCAL);
    if (!lib) y0_fatal("vulkan: MoltenVK not found (brew install molten-vk or set Y0_MOLTENVK)");
    gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vkGetInstanceProcAddr");
    gdpa = (PFN_vkGetDeviceProcAddr)dlsym(lib, "vkGetDeviceProcAddr");
}

void* y0vk_resolve(const char* name) {
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, load);
    void* p = dlsym(lib, name);
    if (!p && last_inst) p = (void*)gipa(last_inst, name);
    if (!p && last_dev) p = (void*)gdpa(last_dev, name);
    if (!p) p = (void*)gipa(NULL, name);
    return p;
}
#define REAL(n) static PFN_##n r_##n; if (!r_##n) r_##n = (PFN_##n)y0vk_resolve(#n)

static int is_win32_wsi(const char* n) {
    return !strcmp(n, "vkCreateWin32SurfaceKHR") || !strcmp(n, "vkGetPhysicalDeviceWin32PresentationSupportKHR");
}
static uint64_t guest_proc(const char* n, int ok) {
    if (!ok || !y0_host_impl("vulkan-1", n)) return 0;
    return y0_thunk_for("vulkan-1", n);
}
void y0vk_vkGetInstanceProcAddr(y0_ctx* c) {
    y0vk_resolve("vkGetInstanceProcAddr");
    VkInstance inst = (VkInstance)ARG(c, 0);
    const char* n = (const char*)ARG(c, 1);
    int ok = is_win32_wsi(n) ? gipa(inst, "vkCreateMetalSurfaceEXT") != NULL : gipa(inst, n) != NULL;
    RET(c, guest_proc(n, ok));
}
void y0vk_vkGetDeviceProcAddr(y0_ctx* c) {
    y0vk_resolve("vkGetDeviceProcAddr");
    const char* n = (const char*)ARG(c, 1);
    RET(c, guest_proc(n, gdpa((VkDevice)ARG(c, 0), n) != NULL));
}

static const char* hidden_inst[] = { "VK_EXT_metal_surface", "VK_MVK_macos_surface", "VK_MVK_moltenvk", NULL };
static const char* hidden_dev[] = { "VK_KHR_portability_subset", "VK_EXT_metal_objects", NULL };
static int listed(const char* const* l, const char* n) {
    for (; *l; l++) if (!strcmp(*l, n)) return 1;
    return 0;
}
static VkResult ext_out(VkExtensionProperties* all, uint32_t n, const char** hide, const VkExtensionProperties* add, uint32_t* count, VkExtensionProperties* out) {
    uint32_t m = 0;
    for (uint32_t i = 0; i < n; i++) if (!listed(hide, all[i].extensionName)) all[m++] = all[i];
    for (; add && add->specVersion; add++) all[m++] = *add;
    VkResult r = VK_SUCCESS;
    if (out) {
        if (*count < m) { m = *count; r = VK_INCOMPLETE; }
        memcpy(out, all, m * sizeof *all);
    }
    *count = m;
    free(all);
    return r;
}
void y0vk_vkEnumerateInstanceExtensionProperties(y0_ctx* c) {
    REAL(vkEnumerateInstanceExtensionProperties);
    const char* layer = (const char*)ARG(c, 0);
    uint32_t n = 0;
    VkResult r = r_vkEnumerateInstanceExtensionProperties(layer, &n, NULL);
    VkExtensionProperties* all = calloc(n + 2, sizeof *all);
    if (r >= 0) r = r_vkEnumerateInstanceExtensionProperties(layer, &n, all);
    if (r < 0) { free(all); RET(c, (int64_t)r); return; }
    static const VkExtensionProperties added[] = { { "VK_KHR_win32_surface", 6 }, { "VK_KHR_portability_enumeration", 1 }, { "", 0 } };
    RET(c, (int64_t)ext_out(all, n, hidden_inst, layer ? NULL : added, (uint32_t*)ARG(c, 1), (VkExtensionProperties*)ARG(c, 2)));
}
void y0vk_vkEnumerateDeviceExtensionProperties(y0_ctx* c) {
    REAL(vkEnumerateDeviceExtensionProperties);
    VkPhysicalDevice pd = (VkPhysicalDevice)ARG(c, 0);
    const char* layer = (const char*)ARG(c, 1);
    uint32_t n = 0;
    VkResult r = r_vkEnumerateDeviceExtensionProperties(pd, layer, &n, NULL);
    VkExtensionProperties* all = calloc(n + 1, sizeof *all);
    if (r >= 0) r = r_vkEnumerateDeviceExtensionProperties(pd, layer, &n, all);
    if (r < 0) { free(all); RET(c, (int64_t)r); return; }
    RET(c, (int64_t)ext_out(all, n, hidden_dev, NULL, (uint32_t*)ARG(c, 2), (VkExtensionProperties*)ARG(c, 3)));
}

typedef struct { uint64_t fn, ud; } guest_cb;
static VkBool32 utils_cb(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT types, const VkDebugUtilsMessengerCallbackDataEXT* d, void* u) {
    guest_cb* g = u;
    if (!y0vk_ctx) return VK_FALSE;
    return (VkBool32)y0_guest_call(y0vk_ctx, g->fn, 4, (uint64_t[]){ sev, types, (uint64_t)d, g->ud });
}
static VkBool32 report_cb(VkDebugReportFlagsEXT flags, VkDebugReportObjectTypeEXT type, uint64_t obj, size_t loc, int32_t code, const char* prefix, const char* msg, void* u) {
    guest_cb* g = u;
    if (!y0vk_ctx) return VK_FALSE;
    return (VkBool32)y0_guest_call(y0vk_ctx, g->fn, 8, (uint64_t[]){ flags, type, obj, loc, (uint64_t)(int64_t)code, (uint64_t)prefix, (uint64_t)msg, g->ud });
}
typedef struct { void** fn; void** ud; void* fn0; void* ud0; } patch;
static int wrap_callbacks(const void* chain, patch* p, int max) {
    int k = 0;
    for (VkBaseOutStructure* s = (VkBaseOutStructure*)chain; s && k < max; s = s->pNext) {
        void **fn = NULL, **ud = NULL, *tramp = NULL;
        if (s->sType == VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT) {
            VkDebugUtilsMessengerCreateInfoEXT* m = (void*)s;
            fn = (void**)&m->pfnUserCallback; ud = &m->pUserData; tramp = (void*)utils_cb;
        } else if (s->sType == VK_STRUCTURE_TYPE_DEBUG_REPORT_CALLBACK_CREATE_INFO_EXT) {
            VkDebugReportCallbackCreateInfoEXT* m = (void*)s;
            fn = (void**)&m->pfnCallback; ud = &m->pUserData; tramp = (void*)report_cb;
        }
        if (!fn || !*fn) continue;
        guest_cb* g = malloc(sizeof *g);
        *g = (guest_cb){ (uint64_t)*fn, (uint64_t)*ud };
        p[k++] = (patch){ fn, ud, *fn, *ud };
        *fn = tramp;
        *ud = g;
    }
    return k;
}
static void unwrap_callbacks(patch* p, int k) {
    while (k--) { *p[k].fn = p[k].fn0; *p[k].ud = p[k].ud0; }
}

void y0vk_vkCreateInstance(y0_ctx* c) {
    REAL(vkCreateInstance);
    VkInstanceCreateInfo ci = *(const VkInstanceCreateInfo*)ARG(c, 0);
    const char** ext = calloc(ci.enabledExtensionCount + 1, sizeof *ext);
    uint32_t m = 0;
    for (uint32_t i = 0; i < ci.enabledExtensionCount; i++) {
        const char* e = ci.ppEnabledExtensionNames[i];
        if (strcmp(e, "VK_KHR_portability_enumeration")) ext[m++] = !strcmp(e, "VK_KHR_win32_surface") ? "VK_EXT_metal_surface" : e;
    }
    ci.enabledExtensionCount = m;
    ci.ppEnabledExtensionNames = ext;
    ci.flags &= ~VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
    ci.enabledLayerCount = 0;
    ci.ppEnabledLayerNames = NULL;
    patch p[8];
    int k = wrap_callbacks(ci.pNext, p, 8);
    y0_ctx* s = y0vk_ctx;
    y0vk_ctx = c;
    VkInstance* out = (VkInstance*)ARG(c, 2);
    VkResult r = r_vkCreateInstance(&ci, NULL, out);
    y0vk_ctx = s;
    unwrap_callbacks(p, k);
    free(ext);
    if (r == VK_SUCCESS) last_inst = *out;
    RET(c, (int64_t)r);
}

static int metal_objs;
void y0vk_vkCreateDevice(y0_ctx* c) {
    REAL(vkCreateDevice);
    REAL(vkEnumerateDeviceExtensionProperties);
    VkPhysicalDevice pd = (VkPhysicalDevice)ARG(c, 0);
    VkDeviceCreateInfo ci = *(const VkDeviceCreateInfo*)ARG(c, 1);
    uint32_t n = 0;
    r_vkEnumerateDeviceExtensionProperties(pd, NULL, &n, NULL);
    VkExtensionProperties* all = calloc(n + 1, sizeof *all);
    r_vkEnumerateDeviceExtensionProperties(pd, NULL, &n, all);
    int subset = 0, objs = 0;
    for (uint32_t i = 0; i < n; i++) subset |= !strcmp(all[i].extensionName, "VK_KHR_portability_subset"), objs |= !strcmp(all[i].extensionName, "VK_EXT_metal_objects");
    free(all);
    const char** ext = calloc(ci.enabledExtensionCount + 2, sizeof *ext);
    uint32_t m = 0;
    for (uint32_t i = 0; i < ci.enabledExtensionCount; i++)
        if (strcmp(ci.ppEnabledExtensionNames[i], "VK_KHR_portability_subset") && strcmp(ci.ppEnabledExtensionNames[i], "VK_EXT_metal_objects")) ext[m++] = ci.ppEnabledExtensionNames[i];
    if (subset) ext[m++] = "VK_KHR_portability_subset";
    if (objs) ext[m++] = "VK_EXT_metal_objects";
    metal_objs = objs;
    ci.enabledExtensionCount = m;
    ci.ppEnabledExtensionNames = ext;
    ci.enabledLayerCount = 0;
    ci.ppEnabledLayerNames = NULL;
    VkDevice* out = (VkDevice*)ARG(c, 3);
    y0_ctx* s = y0vk_ctx;
    y0vk_ctx = c;
    VkResult r = r_vkCreateDevice(pd, &ci, NULL, out);
    y0vk_ctx = s;
    free(ext);
    if (r == VK_SUCCESS) last_dev = *out;
    RET(c, (int64_t)r);
}

void y0vk_vkCreateDebugUtilsMessengerEXT(y0_ctx* c) {
    REAL(vkCreateDebugUtilsMessengerEXT);
    VkDebugUtilsMessengerCreateInfoEXT ci = *(const VkDebugUtilsMessengerCreateInfoEXT*)ARG(c, 1);
    ci.pNext = NULL;
    patch p[1];
    wrap_callbacks(&ci, p, 1);
    RET(c, (int64_t)r_vkCreateDebugUtilsMessengerEXT((VkInstance)ARG(c, 0), &ci, NULL, (VkDebugUtilsMessengerEXT*)ARG(c, 3)));
}
void y0vk_vkCreateDebugReportCallbackEXT(y0_ctx* c) {
    REAL(vkCreateDebugReportCallbackEXT);
    VkDebugReportCallbackCreateInfoEXT ci = *(const VkDebugReportCallbackCreateInfoEXT*)ARG(c, 1);
    ci.pNext = NULL;
    patch p[1];
    wrap_callbacks(&ci, p, 1);
    RET(c, (int64_t)r_vkCreateDebugReportCallbackEXT((VkInstance)ARG(c, 0), &ci, NULL, (VkDebugReportCallbackEXT*)ARG(c, 3)));
}

typedef struct { VkSurfaceKHR s; uint64_t hwnd; } surf_ent;
static surf_ent surfs[64];
static pthread_mutex_t surf_m = PTHREAD_MUTEX_INITIALIZER;
int y0_client_size(uint64_t hwnd, int* cw, int* ch);
void y0vk_vkCreateWin32SurfaceKHR(y0_ctx* c) {
    REAL(vkCreateMetalSurfaceEXT);
    uint64_t hwnd = *(const uint64_t*)(ARG(c, 1) + 32);
    CAMetalLayer* layer = (__bridge CAMetalLayer*)y0_metal_layer(hwnd);
    if (!layer || !r_vkCreateMetalSurfaceEXT) { RET(c, (int64_t)VK_ERROR_INITIALIZATION_FAILED); return; }
    layer.contentsScale = 1.0;
    VkMetalSurfaceCreateInfoEXT ci = { VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT, NULL, 0, layer };
    VkSurfaceKHR* out = (VkSurfaceKHR*)ARG(c, 3);
    VkResult r = r_vkCreateMetalSurfaceEXT((VkInstance)ARG(c, 0), &ci, NULL, out);
    if (r == VK_SUCCESS) {
        pthread_mutex_lock(&surf_m);
        int i = 0;
        while (i < 64 && surfs[i].s) i++;
        if (i < 64) surfs[i] = (surf_ent){ *out, hwnd };
        pthread_mutex_unlock(&surf_m);
    }
    RET(c, (int64_t)r);
}
typedef struct { VkSwapchainKHR sc; VkSurfaceKHR surf; VkExtent2D ext; } chain_ent;
static chain_ent chains[64];
static void client_extent(VkSurfaceKHR s, VkSurfaceCapabilitiesKHR* o) {
    uint64_t hwnd = 0;
    pthread_mutex_lock(&surf_m);
    for (int i = 0; i < 64; i++) if (surfs[i].s == s) hwnd = surfs[i].hwnd;
    pthread_mutex_unlock(&surf_m);
    int w, h;
    if (!hwnd || !y0_client_size(hwnd, &w, &h)) return;
    o->currentExtent = (VkExtent2D){ (uint32_t)w, (uint32_t)h };
    if (o->maxImageExtent.width < (uint32_t)w) o->maxImageExtent.width = (uint32_t)w;
    if (o->maxImageExtent.height < (uint32_t)h) o->maxImageExtent.height = (uint32_t)h;
}
void y0vk_vkGetPhysicalDeviceSurfaceCapabilitiesKHR(y0_ctx* c) {
    REAL(vkGetPhysicalDeviceSurfaceCapabilitiesKHR);
    VkSurfaceCapabilitiesKHR* o = (VkSurfaceCapabilitiesKHR*)ARG(c, 2);
    VkResult r = r_vkGetPhysicalDeviceSurfaceCapabilitiesKHR((VkPhysicalDevice)ARG(c, 0), (VkSurfaceKHR)ARG(c, 1), o);
    if (r == VK_SUCCESS) client_extent((VkSurfaceKHR)ARG(c, 1), o);
    RET(c, (int64_t)r);
}
void y0vk_vkGetPhysicalDeviceSurfaceCapabilities2KHR(y0_ctx* c) {
    REAL(vkGetPhysicalDeviceSurfaceCapabilities2KHR);
    const VkPhysicalDeviceSurfaceInfo2KHR* in = (const VkPhysicalDeviceSurfaceInfo2KHR*)ARG(c, 1);
    VkSurfaceCapabilities2KHR* o = (VkSurfaceCapabilities2KHR*)ARG(c, 2);
    VkResult r = r_vkGetPhysicalDeviceSurfaceCapabilities2KHR((VkPhysicalDevice)ARG(c, 0), in, o);
    if (r == VK_SUCCESS && in) client_extent(in->surface, &o->surfaceCapabilities);
    RET(c, (int64_t)r);
}
void y0vk_vkGetPhysicalDeviceWin32PresentationSupportKHR(y0_ctx* c) { RET(c, VK_TRUE); }

void y0_shot(id<MTLTexture> t, id<MTLCommandBuffer> cb);
static VkSwapchainKHR shot_sc;
static VkImage shot_imgs[16];
static uint32_t shot_n;
void y0vk_vkCreateSwapchainKHR(y0_ctx* c) {
    REAL(vkCreateSwapchainKHR);
    VkSwapchainCreateInfoKHR ci = *(const VkSwapchainCreateInfoKHR*)ARG(c, 1);
    if (metal_objs && getenv("Y0_SHOT")) ci.imageUsage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    VkSwapchainKHR* out = (VkSwapchainKHR*)ARG(c, 3);
    VkResult r = r_vkCreateSwapchainKHR((VkDevice)ARG(c, 0), &ci, NULL, out);
    if (r == VK_SUCCESS) {
        pthread_mutex_lock(&surf_m);
        int i = 0;
        while (i < 64 && chains[i].sc && chains[i].sc != ci.oldSwapchain) i++;
        if (i < 64) chains[i] = (chain_ent){ *out, ci.surface, ci.imageExtent };
        pthread_mutex_unlock(&surf_m);
    }
    RET(c, (int64_t)r);
}
static VkResult fit(VkSwapchainKHR sc, VkResult r) {
    if (r != VK_SUBOPTIMAL_KHR) return r;
    VkSurfaceKHR surf = VK_NULL_HANDLE;
    VkExtent2D e = { 0, 0 };
    pthread_mutex_lock(&surf_m);
    for (int i = 0; i < 64; i++) if (chains[i].sc == sc) { surf = chains[i].surf; e = chains[i].ext; }
    pthread_mutex_unlock(&surf_m);
    VkSurfaceCapabilitiesKHR caps = { 0 };
    client_extent(surf, &caps);
    return caps.currentExtent.width == e.width && caps.currentExtent.height == e.height && e.width ? VK_SUCCESS : r;
}
void y0vk_vkAcquireNextImageKHR(y0_ctx* c) {
    REAL(vkAcquireNextImageKHR);
    VkSwapchainKHR sc = (VkSwapchainKHR)ARG(c, 1);
    VkResult r = r_vkAcquireNextImageKHR((VkDevice)ARG(c, 0), sc, ARG(c, 2), (VkSemaphore)ARG(c, 3), (VkFence)ARG(c, 4), (uint32_t*)ARG(c, 5));
    RET(c, (int64_t)fit(sc, r));
}
void y0vk_vkQueuePresentKHR(y0_ctx* c) {
    REAL(vkQueuePresentKHR);
    REAL(vkGetSwapchainImagesKHR);
    REAL(vkExportMetalObjectsEXT);
    VkQueue q = (VkQueue)ARG(c, 0);
    const VkPresentInfoKHR* pi = (const VkPresentInfoKHR*)ARG(c, 1);
    id<MTLTexture> tex = nil;
    id<MTLCommandBuffer> cb = nil;
    if (metal_objs && r_vkExportMetalObjectsEXT && last_dev && pi->swapchainCount) {
        if (shot_sc != pi->pSwapchains[0]) {
            shot_sc = pi->pSwapchains[0];
            shot_n = 16;
            if (r_vkGetSwapchainImagesKHR(last_dev, shot_sc, &shot_n, shot_imgs) < 0) shot_n = 0;
        }
        uint32_t idx = pi->pImageIndices[0];
        if (idx < shot_n) {
            VkExportMetalTextureInfoEXT ti = { VK_STRUCTURE_TYPE_EXPORT_METAL_TEXTURE_INFO_EXT, NULL, shot_imgs[idx], VK_NULL_HANDLE, VK_NULL_HANDLE, VK_IMAGE_ASPECT_PLANE_0_BIT, nil };
            VkExportMetalCommandQueueInfoEXT qi = { VK_STRUCTURE_TYPE_EXPORT_METAL_COMMAND_QUEUE_INFO_EXT, &ti, q, nil };
            VkExportMetalObjectsInfoEXT oi = { VK_STRUCTURE_TYPE_EXPORT_METAL_OBJECTS_INFO_EXT, &qi };
            r_vkExportMetalObjectsEXT(last_dev, &oi);
            tex = ti.mtlTexture;
            if (qi.mtlCommandQueue && tex && !tex.framebufferOnly) cb = [qi.mtlCommandQueue commandBuffer];
        }
    }
    y0_shot(cb ? tex : nil, cb);
    [cb commit];
    VkResult r = r_vkQueuePresentKHR(q, pi);
    if (pi->pResults) for (uint32_t i = 0; i < pi->swapchainCount; i++) pi->pResults[i] = fit(pi->pSwapchains[i], pi->pResults[i]);
    RET(c, (int64_t)(pi->swapchainCount ? fit(pi->pSwapchains[0], r) : r));
}
void y0vk_vkDestroySwapchainKHR(y0_ctx* c) {
    REAL(vkDestroySwapchainKHR);
    VkSwapchainKHR sc = (VkSwapchainKHR)ARG(c, 1);
    pthread_mutex_lock(&surf_m);
    for (int i = 0; i < 64; i++) if (chains[i].sc == sc) chains[i].sc = VK_NULL_HANDLE;
    pthread_mutex_unlock(&surf_m);
    if (shot_sc == sc) shot_sc = VK_NULL_HANDLE;
    r_vkDestroySwapchainKHR((VkDevice)ARG(c, 0), sc, NULL);
}
void y0vk_vkDestroySurfaceKHR(y0_ctx* c) {
    REAL(vkDestroySurfaceKHR);
    VkSurfaceKHR s = (VkSurfaceKHR)ARG(c, 1);
    pthread_mutex_lock(&surf_m);
    for (int i = 0; i < 64; i++) if (surfs[i].s == s) surfs[i].s = VK_NULL_HANDLE;
    pthread_mutex_unlock(&surf_m);
    r_vkDestroySurfaceKHR((VkInstance)ARG(c, 0), s, NULL);
}
