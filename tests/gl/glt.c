#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/wglext.h>

void* memset(void* d, int c, size_t n) { unsigned char* p = d; while (n--) *p++ = (unsigned char)c; return d; }
void* memcpy(void* d, const void* s, size_t n) { unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }

enum { W = 64, H = 48 };
static char info[8192];
static int info_n;
static unsigned char px[W * H * 4];

static void log_line(const char* s) {
    DWORD n;
    HANDLE f = CreateFileA("glt.log", FILE_APPEND_DATA, 0, NULL, OPEN_ALWAYS, 0, NULL);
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
static int has(const char* list, const char* word) {
    int n = lstrlenA(word);
    for (const char* p = list; p && *p; p++) {
        int i = 0;
        while (i < n && p[i] == word[i]) i++;
        if (i == n && (p[n] == ' ' || !p[n]) && (p == list || p[-1] == ' ')) return 1;
    }
    return 0;
}
static void readback(const char* name, int w, int h) {
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    save(name, px, (DWORD)(w * h * 4));
}

#define P(t, n) static t n;
#define FUNCS(X) \
    X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) X(PFNGLGENBUFFERSPROC, glGenBuffers) \
    X(PFNGLBINDBUFFERPROC, glBindBuffer) X(PFNGLBUFFERDATAPROC, glBufferData) X(PFNGLCREATESHADERPROC, glCreateShader) \
    X(PFNGLSHADERSOURCEPROC, glShaderSource) X(PFNGLCOMPILESHADERPROC, glCompileShader) X(PFNGLGETSHADERIVPROC, glGetShaderiv) \
    X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) X(PFNGLCREATEPROGRAMPROC, glCreateProgram) X(PFNGLATTACHSHADERPROC, glAttachShader) \
    X(PFNGLLINKPROGRAMPROC, glLinkProgram) X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) X(PFNGLUSEPROGRAMPROC, glUseProgram) \
    X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer) X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) \
    X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) X(PFNGLUNIFORM4FPROC, glUniform4f) X(PFNGLUNIFORM1IPROC, glUniform1i) \
    X(PFNGLUNIFORM1FPROC, glUniform1f) X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) \
    X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus) \
    X(PFNGLACTIVETEXTUREPROC, glActiveTexture) X(PFNGLBLITFRAMEBUFFERPROC, glBlitFramebuffer) \
    X(PFNGLGETFRAMEBUFFERATTACHMENTPARAMETERIVPROC, glGetFramebufferAttachmentParameteriv) X(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers) \
    X(PFNGLGETSTRINGIPROC, glGetStringi) X(PFNGLDRAWBUFFERSPROC, glDrawBuffers) X(PFNGLCLEARBUFFERFVPROC, glClearBufferfv)
FUNCS(P)
static PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB;
static PFNWGLCHOOSEPIXELFORMATARBPROC wglChoosePixelFormatARB;
static PFNWGLGETPIXELFORMATATTRIBIVARBPROC wglGetPixelFormatAttribivARB;
static PFNWGLGETEXTENSIONSSTRINGARBPROC wglGetExtensionsStringARB;
static PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT;
static PFNWGLGETSWAPINTERVALEXTPROC wglGetSwapIntervalEXT;

static HWND make_window(const char* cls) {
    WNDCLASSA wc = { 0 };
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = cls;
    RegisterClassA(&wc);
    return CreateWindowExA(0, cls, cls, WS_POPUP, 0, 0, W, H, NULL, NULL, wc.hInstance, NULL);
}

static void test_legacy(HDC dc) {
    GLint v[4];
    glGetIntegerv(GL_VIEWPORT, v);
    I("legacy viewport %d %d %d %d", v[0], v[1], v[2], v[3]);
    GLint r, g, b, a, d, s, db;
    glGetIntegerv(GL_RED_BITS, &r); glGetIntegerv(GL_GREEN_BITS, &g); glGetIntegerv(GL_BLUE_BITS, &b); glGetIntegerv(GL_ALPHA_BITS, &a);
    glGetIntegerv(GL_DEPTH_BITS, &d); glGetIntegerv(GL_STENCIL_BITS, &s); glGetIntegerv(GL_DOUBLEBUFFER, &db);
    I("legacy bits rgba %d %d %d %d depth %d stencil %d doublebuffer %d", r, g, b, a, d, s, db);
    glGetIntegerv(GL_DRAW_BUFFER, &db);
    I("legacy draw buffer %x", db);
    glDisable(GL_DITHER);
    glClearColor(0.2f, 0.4f, 0.6f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, W, 0, H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(0.8f, 0.2f, 0.0f);
    glBegin(GL_TRIANGLES);
    glVertex2f(4, 4); glVertex2f(60, 8); glVertex2f(20, 44);
    glEnd();
    glColor4ub(0, 255, 51, 255);
    glRectf(40, 30, 56, 44);
    glEnable(GL_SCISSOR_TEST);
    glScissor(2, 30, 10, 10);
    glClearColor(1, 1, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
    readback("legacy", W, H);
    I("legacy error %x", glGetError());
    I("swap %d", SwapBuffers(dc));
}

static GLuint compile(const char* vs, const char* fs) {
    GLuint p = glCreateProgram();
    const char* src[2] = { vs, fs };
    GLenum kind[2] = { GL_VERTEX_SHADER, GL_FRAGMENT_SHADER };
    for (int i = 0; i < 2; i++) {
        GLuint s = glCreateShader(kind[i]);
        glShaderSource(s, 1, &src[i], NULL);
        glCompileShader(s);
        GLint ok = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) { char l[512]; glGetShaderInfoLog(s, sizeof l, NULL, l); log_line(l); }
        glAttachShader(p, s);
    }
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    I("link %d", ok);
    return p;
}

static const char* vs_tri = "#version 330 core\nlayout(location = 0) in vec3 pos;\nlayout(location = 1) in vec2 uv;\nout vec2 t;\n"
                            "uniform float scale;\nvoid main() { t = uv; gl_Position = vec4(pos.xy * scale, pos.z, 1.0); }\n";
static const char* fs_col = "#version 330 core\nuniform vec4 color;\nout vec4 o;\nvoid main() { o = color; }\n";
static const char* fs_tex = "#version 330 core\nin vec2 t;\nuniform sampler2D tex;\nout vec4 o;\nvoid main() { o = texture(tex, t); }\n";

static void test_core(HDC dc) {
    GLint v[4];
    glGetIntegerv(GL_VIEWPORT, v);
    I("core viewport %d %d %d %d", v[0], v[1], v[2], v[3]);
    GLint fb = -1, db = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &fb);
    glGetIntegerv(GL_DRAW_BUFFER, &db);
    I("core framebuffer %d draw buffer %x", fb, db);
    GLint t = 0, ds = 0, ss = 0;
    glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, GL_BACK_LEFT, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &t);
    glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, GL_DEPTH, GL_FRAMEBUFFER_ATTACHMENT_DEPTH_SIZE, &ds);
    glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, GL_STENCIL, GL_FRAMEBUFFER_ATTACHMENT_STENCIL_SIZE, &ss);
    I("default attachment type %x depth %d stencil %d", t, ds, ss);
    GLint ne = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &ne);
    I("extensions listed %d", ne > 0 && glGetStringi(GL_EXTENSIONS, 0) != NULL);
    glGetError();

    GLuint vao, vb;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vb);
    glBindBuffer(GL_ARRAY_BUFFER, vb);
    static const float verts[] = {
        -0.875f, -0.8f, 0.5f, 0, 0,  0.9f, -0.6f, 0.5f, 1, 0,  -0.3f, 0.85f, 0.5f, 0, 1,
        -1, -1, 0, 0, 0,  1, -1, 0, 1, 0,  -1, 1, 0, 0, 1,  1, -1, 0, 1, 0,  1, 1, 0, 1, 1,  -1, 1, 0, 0, 1,
        -0.5f, -0.9f, -0.5f, 0, 0,  0.5f, -0.9f, -0.5f, 0, 0,  0, 0.9f, 0.9f, 0, 0,
    };
    glBufferData(GL_ARRAY_BUFFER, sizeof verts, verts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 20, (void*)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 20, (void*)12);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);

    GLuint pc = compile(vs_tri, fs_col), pt = compile(vs_tri, fs_tex);
    glUseProgram(pc);
    glUniform1f(glGetUniformLocation(pc, "scale"), 1.0f);
    glClearColor(0.0f, 0.2f, 0.4f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUniform4f(glGetUniformLocation(pc, "color"), 1.0f, 0.6f, 0.2f, 0.8f);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    readback("core_triangle", W, H);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUniform4f(glGetUniformLocation(pc, "color"), 0.2f, 1.0f, 0.4f, 1.0f);
    glDrawArrays(GL_TRIANGLES, 9, 3);
    glUniform4f(glGetUniformLocation(pc, "color"), 1.0f, 0.0f, 0.6f, 1.0f);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDisable(GL_DEPTH_TEST);
    readback("core_depth", W, H);

    static unsigned char tex[4 * 4 * 4];
    for (int i = 0; i < 16; i++) {
        tex[i * 4 + 0] = (unsigned char)(i * 17);
        tex[i * 4 + 1] = (unsigned char)(255 - i * 17);
        tex[i * 4 + 2] = (i ^ (i >> 2)) & 1 ? 255 : 0;
        tex[i * 4 + 3] = 255;
    }
    GLuint tx, rt, fbo;
    glGenTextures(1, &tx);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tx);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 4, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glGenTextures(1, &rt);
    glBindTexture(GL_TEXTURE_2D, rt);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 32, 32, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt, 0);
    I("fbo status %x", glCheckFramebufferStatus(GL_FRAMEBUFFER));
    glViewport(0, 0, 32, 32);
    static const float red[4] = { 0.8f, 0.0f, 0.0f, 1.0f };
    glClearBufferfv(GL_COLOR, 0, red);
    glBindTexture(GL_TEXTURE_2D, tx);
    glUseProgram(pt);
    glUniform1i(glGetUniformLocation(pt, "tex"), 0);
    glUniform1f(glGetUniformLocation(pt, "scale"), 0.75f);
    glDrawArrays(GL_TRIANGLES, 3, 6);
    readback("fbo_texture", 32, 32);

    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &fb);
    I("draw framebuffer after rebind %d", fb);
    glDrawBuffer(GL_BACK);
    glViewport(0, 0, W, H);
    glClearColor(0.4f, 0.4f, 0.4f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glBlitFramebuffer(0, 0, 32, 32, 8, 4, 40, 36, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBlitFramebuffer(0, 0, 32, 32, 44, 4, 60, 20, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glReadBuffer(GL_BACK);
    readback("blit_default", W, H);
    I("core error %x", glGetError());

    glBindTexture(GL_TEXTURE_2D, rt);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 16, 10, 16, 16);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
    readback("copy_from_default", 32, 32);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &fbo);
    I("copy error %x", glGetError());
    BOOL si = wglSwapIntervalEXT(0);
    I("swap interval set %d get %d", si, wglGetSwapIntervalEXT());
    I("swap %d", SwapBuffers(dc));
    glClearColor(0.6f, 0.2f, 0.8f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    readback("after_swap", W, H);
}

void start(void) {
    DeleteFileA("glt.log");
    HWND hwnd = make_window("glt");
    HDC dc = GetDC(hwnd);
    PIXELFORMATDESCRIPTOR pfd = { sizeof pfd, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32 };
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;
    int pf = ChoosePixelFormat(dc, &pfd);
    PIXELFORMATDESCRIPTOR got;
    DescribePixelFormat(dc, pf, sizeof got, &got);
    I("pixel format ok %d color %d depth %d stencil %d double %d", pf > 0, got.cColorBits, got.cDepthBits, got.cStencilBits, !!(got.dwFlags & PFD_DOUBLEBUFFER));
    I("create before set %d", wglCreateContext(dc) != NULL);
    BOOL set = SetPixelFormat(dc, pf, &pfd);
    I("set %d get %d", set, GetPixelFormat(dc) == pf);
    I("proc before context %d", wglGetProcAddress("glGenBuffers") != NULL);
    HGLRC legacy = wglCreateContext(dc);
    I("legacy %d current %d", legacy != NULL, wglMakeCurrent(dc, legacy));
    I("current matches %d %d", wglGetCurrentContext() == legacy, wglGetCurrentDC() == dc);
    log_line((const char*)glGetString(GL_RENDERER));
    log_line((const char*)glGetString(GL_VERSION));
    wglGetExtensionsStringARB = (PFNWGLGETEXTENSIONSSTRINGARBPROC)wglGetProcAddress("wglGetExtensionsStringARB");
    const char* we = wglGetExtensionsStringARB ? wglGetExtensionsStringARB(dc) : "";
    I("wgl ext create_context %d profile %d pixel_format %d swap_control %d", has(we, "WGL_ARB_create_context"), has(we, "WGL_ARB_create_context_profile"),
      has(we, "WGL_ARB_pixel_format"), has(we, "WGL_EXT_swap_control"));
    wglCreateContextAttribsARB = (PFNWGLCREATECONTEXTATTRIBSARBPROC)wglGetProcAddress("wglCreateContextAttribsARB");
    wglChoosePixelFormatARB = (PFNWGLCHOOSEPIXELFORMATARBPROC)wglGetProcAddress("wglChoosePixelFormatARB");
    wglGetPixelFormatAttribivARB = (PFNWGLGETPIXELFORMATATTRIBIVARBPROC)wglGetProcAddress("wglGetPixelFormatAttribivARB");
    wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
    wglGetSwapIntervalEXT = (PFNWGLGETSWAPINTERVALEXTPROC)wglGetProcAddress("wglGetSwapIntervalEXT");
    I("procs %d %d %d unknown %d", wglCreateContextAttribsARB != NULL, wglChoosePixelFormatARB != NULL, wglGetProcAddress("glGenBuffers") != NULL,
      wglGetProcAddress("glNotARealFunction") != NULL);
    test_legacy(dc);

    int attrs[] = { WGL_DRAW_TO_WINDOW_ARB, 1, WGL_SUPPORT_OPENGL_ARB, 1, WGL_DOUBLE_BUFFER_ARB, 1, WGL_PIXEL_TYPE_ARB, WGL_TYPE_RGBA_ARB,
                    WGL_COLOR_BITS_ARB, 24, WGL_DEPTH_BITS_ARB, 24, WGL_STENCIL_BITS_ARB, 8, 0 };
    int fmt = 0;
    UINT nf = 0;
    BOOL ok = wglChoosePixelFormatARB(dc, attrs, NULL, 1, &fmt, &nf);
    int q[3] = { WGL_DEPTH_BITS_ARB, WGL_STENCIL_BITS_ARB, WGL_ACCELERATION_ARB }, qv[3] = { 0 };
    wglGetPixelFormatAttribivARB(dc, fmt, 0, 3, q, qv);
    I("choose arb %d count %d depth %d stencil %d accel %x", ok, nf > 0, qv[0], qv[1], qv[2]);

    int ca[] = { WGL_CONTEXT_MAJOR_VERSION_ARB, 3, WGL_CONTEXT_MINOR_VERSION_ARB, 3, WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB, 0 };
    HGLRC core = wglCreateContextAttribsARB(dc, NULL, ca);
    I("core %d current %d", core != NULL, wglMakeCurrent(dc, core));
    I("delete legacy %d", wglDeleteContext(legacy));
#define L(t, n) n = (t)wglGetProcAddress(#n);
    FUNCS(L)
    log_line((const char*)glGetString(GL_VERSION));
    if (core && glGenVertexArrays && glBlitFramebuffer) test_core(dc);
    I("release %d current %d", wglMakeCurrent(NULL, NULL), wglGetCurrentContext() != NULL);
    I("delete core %d", wglDeleteContext(core));
    ReleaseDC(hwnd, dc);
    DestroyWindow(hwnd);
    save("info", info, info_n);
    log_line("done");
    ExitProcess(0);
}
