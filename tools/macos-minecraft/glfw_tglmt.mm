// glfw_tglmt.mm — libglfw.dylib thay thế cho macOS: Cocoa window +
// CAMetalLayer + TGLMT (GLFWShim C API). Export toàn bộ symbol GLFW 3.4
// mà LWJGL 3.3.1 cần; phần lõi (window/context/proc/swap/events/input)
// chạy thật, phần phụ (joystick/vulkan/EGL/OSMesa) stub trả mặc định an toàn.
// Chạy cùng JVM main thread (-XstartOnFirstThread) như GLFW gốc.
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import <Metal/Metal.h>
#import <objc/runtime.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <map>
#include <vector>
#include <string>
#include <ctime>
#include <dlfcn.h>

// ---- TGLMT shim C API (khai báo thẳng, tránh include namespace header) ----
extern "C" {
struct TGLMT_Window;
TGLMT_Window* TGLMT_CreateWindow(unsigned int w, unsigned int h, const char* backend, int depth);
void TGLMT_DestroyWindow(TGLMT_Window* w);
int TGLMT_MakeCurrent(TGLMT_Window* w);
void TGLMT_ClearCurrent(void);
int TGLMT_SwapBuffers(TGLMT_Window* w, void* metalLayer);
void TGLMT_SwapInterval(int interval);
void* TGLMT_GetProcAddress(const char* name);
int TGLMT_HasRealGPU(void);
void TGLMT_ResizeWindow(TGLMT_Window* w, unsigned int width, unsigned int height);
}

// ---- GLFW types/constants (ABI ổn định từ 3.0/3.4, đối chiếu LWJGL jar) ----
struct GLFWwindow;
struct GLFWmonitor;
struct GLFWcursor { int dummy = 0; };
struct GLFWvidmode { int width, height, redBits, greenBits, blueBits, refreshRate; };
struct GLFWgammaramp { unsigned short *red, *green, *blue; unsigned int width; };
struct GLFWgamepadstate { unsigned char buttons[15]; float axes[6]; };
struct GLFWimage { int width, height; unsigned char* pixels; };

typedef void (*GLFWerrorfun)(int, const char*);
typedef void (*GLFWwindowposfun)(GLFWwindow*, int, int);
typedef void (*GLFWwindowsizefun)(GLFWwindow*, int, int);
typedef int (*GLFWwindowclosefun)(GLFWwindow*);
typedef void (*GLFWwindowrefreshfun)(GLFWwindow*);
typedef void (*GLFWwindowfocusfun)(GLFWwindow*, int);
typedef void (*GLFWwindowiconifyfun)(GLFWwindow*, int);
typedef void (*GLFWwindowmaximizefun)(GLFWwindow*, int);
typedef void (*GLFWframebuffersizefun)(GLFWwindow*, int, int);
typedef void (*GLFWwindowcontentscalefun)(GLFWwindow*, float, float);
typedef void (*GLFWkeyfun)(GLFWwindow*, int, int, int, int);
typedef void (*GLFWcharfun)(GLFWwindow*, unsigned int);
typedef void (*GLFWcharmodsfun)(GLFWwindow*, unsigned int, int);
typedef void (*GLFWmousebuttonfun)(GLFWwindow*, int, int, int);
typedef void (*GLFWcursorposfun)(GLFWwindow*, double, double);
typedef void (*GLFWcursorenterfun)(GLFWwindow*, int);
typedef void (*GLFWscrollfun)(GLFWwindow*, double, double);
typedef void (*GLFWdropfun)(GLFWwindow*, int, const char**);
typedef void (*GLFWmonitorfun)(GLFWmonitor*, int);
typedef void (*GLFWjoystickfun)(int, int);

enum {
    GLFW_FALSE = 0, GLFW_TRUE = 1,
    GLFW_RELEASE = 0, GLFW_PRESS = 1, GLFW_REPEAT = 2,
    GLFW_HOVERED = 0x0002000B,
};
// input modes
enum { GLFW_CURSOR = 0x00033001, GLFW_STICKY_KEYS = 0x00033002,
       GLFW_STICKY_MOUSE_BUTTONS = 0x00033003, GLFW_LOCK_KEY_MODS = 0x00033004,
       GLFW_RAW_MOUSE_MOTION = 0x00033005 };
enum { GLFW_CURSOR_NORMAL = 0x00034001, GLFW_CURSOR_HIDDEN = 0x00034002,
       GLFW_CURSOR_DISABLED = 0x00034003, GLFW_CURSOR_CAPTURED = 0x00034004 };
enum { GLFW_MOD_SHIFT = 0x0001, GLFW_MOD_CONTROL = 0x0002, GLFW_MOD_ALT = 0x0004,
       GLFW_MOD_SUPER = 0x0008, GLFW_MOD_CAPS_LOCK = 0x0010, GLFW_MOD_NUM_LOCK = 0x0020 };
// window attribs / hints (unified token space 0x000200xx)
enum { A_FOCUSED = 0x00020001, A_ICONIFIED = 0x00020002, A_RESIZABLE = 0x00020003,
       A_VISIBLE = 0x00020004, A_DECORATED = 0x00020005, A_AUTO_ICONIFY = 0x00020006,
       A_FLOATING = 0x00020007, A_MAXIMIZED = 0x00020008, A_CENTER_CURSOR = 0x00020009,
       A_TRANSPARENT = 0x0002000A, A_HOVERED = 0x0002000B, A_FOCUS_ON_SHOW = 0x0002000C,
       A_MOUSE_PASSTHROUGH = 0x0002000D, A_POSITION_X = 0x0002000E, A_POSITION_Y = 0x0002000F };
// context hints (0x000220xx)
enum { H_CLIENT_API = 0x00022001, H_VERSION_MAJOR = 0x00022002, H_VERSION_MINOR = 0x00022003,
       H_OPENGL_FORWARD_COMPAT = 0x00022005, H_OPENGL_DEBUG = 0x00022006,
       H_OPENGL_PROFILE = 0x00022008, H_SCALE_TO_MONITOR = 0x0002200C };
enum { GLFW_OPENGL_API = 0x00030001, GLFW_OPENGL_ES_API = 0x00030002,
       GLFW_OPENGL_ANY_PROFILE = 0, GLFW_OPENGL_CORE_PROFILE = 0x00032001,
       GLFW_OPENGL_COMPAT_PROFILE = 0x00032002 };
enum { GLFW_PLATFORM_COCOA = 393218, GLFW_ANY_PLATFORM = 393216 };

// ---- key mapping: macOS kVK <-> GLFW key ----
struct KeyMap { int vk; int key; };
static const KeyMap kKeyMap[] = {
    {0,'A'},{1,'S'},{2,'D'},{3,'F'},{4,'H'},{5,'G'},{6,'Z'},{7,'X'},{8,'C'},{9,'V'},
    {11,'B'},{12,'Q'},{13,'W'},{14,'E'},{15,'R'},{16,'Y'},{17,'T'},
    {18,'1'},{19,'2'},{20,'3'},{21,'4'},{22,'6'},{23,'5'},{24,'='},{25,'9'},{26,'7'},
    {27,'-'},{28,'8'},{29,'0'},{30,']'},{31,'O'},{32,'U'},{33,'['},{34,'I'},{35,'P'},
    {37,'L'},{38,'J'},{40,'K'},{41,';'},{45,'N'},{46,'M'},{44,','},{47,'.'},{43,'/'},
    {39,'\''},{42,'\\'},{50,'`'},
    {36,257},{76,335},{48,258},{49,32},{51,259},{53,256},{117,261},{119,269},{115,268},
    {116,266},{121,267},{123,263},{124,262},{125,264},{126,265},
    {57,280},{59,341},{62,345},{58,342},{61,346},{55,343},{54,347},{56,340},{60,344},
    {75,331},{67,332},{78,333},{69,334},{65,330},{81,336},
    {82,320},{83,321},{84,322},{85,323},{86,324},{87,325},{88,326},{89,327},{91,328},{92,329},
};
// F-key kVK: F1=122,F2=120,F3=99,F4=118,F5=96,F6=97,F7=98,F8=100,F9=101,F10=109,F11=103,F12=111,F13=105,F14=107,F15=113,F16=106,F17=64,F18=79,F19=80,F20=90
static const KeyMap kFMap[] = {
    {122,290},{120,291},{99,292},{118,293},{96,294},{97,295},{98,296},{100,297},
    {101,298},{109,299},{103,300},{111,301},{105,302},{107,303},{113,304},{106,305},
    {64,306},{79,307},{80,308},{90,309},
};
static int VkToGlfwKey(int vk) {
    for (auto& e : kKeyMap) if (e.vk == vk) return e.key;
    for (auto& e : kFMap) if (e.vk == vk) return e.key;
    return -1;
}
static int GlfwKeyToVk(int key) {
    for (auto& e : kKeyMap) if (e.key == key) return e.vk;
    for (auto& e : kFMap) if (e.key == key) return e.vk;
    return 0;
}
static const char* GlfwKeyName(int key) {
    switch (key) {
        case 256: return "Escape"; case 257: return "Enter"; case 258: return "Tab";
        case 259: return "Backspace"; case 260: return "Insert"; case 261: return "Delete";
        case 262: return "Right"; case 263: return "Left"; case 264: return "Down";
        case 265: return "Up"; case 266: return "Page Up"; case 267: return "Page Down";
        case 268: return "Home"; case 269: return "End"; case 280: return "Caps Lock";
        case 281: return "Scroll Lock"; case 282: return "Num Lock"; case 283: return "Print Screen";
        case 284: return "Pause"; case 32: return "Space"; case 39: return "Apostrophe";
        case 44: return "Comma"; case 45: return "Minus"; case 46: return "Period";
        case 47: return "Slash"; case 59: return "Semicolon"; case 61: return "Equal";
        case 91: return "Left Bracket"; case 92: return "Backslash"; case 93: return "Right Bracket";
        case 96: return "Grave Accent"; case 340: return "Left Shift"; case 341: return "Left Control";
        case 342: return "Left Alt"; case 343: return "Left Super"; case 344: return "Right Shift";
        case 345: return "Right Control"; case 346: return "Right Alt"; case 347: return "Right Super";
        case 348: return "Menu";
        default: break;
    }
    if (key >= 290 && key <= 314) { static char buf[16]; snprintf(buf, sizeof(buf), "F%d", key - 289); return buf; }
    if (key >= 320 && key <= 329) { static char buf[16]; snprintf(buf, sizeof(buf), "Keypad %d", key - 320); return buf; }
    if (key == 330) return "Keypad ."; if (key == 331) return "Keypad /"; if (key == 332) return "Keypad *";
    if (key == 333) return "Keypad -"; if (key == 334) return "Keypad +"; if (key == 335) return "Keypad Enter";
    if (key == 336) return "Keypad =";
    if ((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9')) {
        static char buf[4]; buf[0] = (char)key; buf[1] = 0; buf[2] = 0; buf[3] = 0; return buf;
    }
    return "";
}

// ---- state ----
struct GLFWmonitor {
    NSScreen* screen = nil;
    GLFWvidmode mode{};
    std::string name;
    void* userPtr = nullptr;
};
static GLFWmonitor gMonitor;

@interface TGLMTWindow : NSWindow
@property (nonatomic, assign) GLFWwindow* gw;
@end
@interface TGLMTView : NSView
@property (nonatomic, assign) GLFWwindow* gw;
@end

struct GLFWwindow {
    NSWindow* nsWin = nil;
    TGLMTView* view = nil;
    CAMetalLayer* layer = nil;
    TGLMT_Window* tw = nil;
    void* userPtr = nullptr;
    bool shouldClose = false;
    bool fullscreen = false;
    NSRect savedFrame{};
    NSUInteger savedStyle = 0;
    int winW = 0, winH = 0;      // points (content)
    int fbW = 0, fbH = 0;        // pixels
    int cursorMode = GLFW_CURSOR_NORMAL;
    bool cursorHiddenApplied = false;
    bool stickyKeys = false, stickyMouse = false, lockMods = false, rawMotion = false;
    double curX = 0, curY = 0;         // reported (virtual when disabled)
    double virtX = 0, virtY = 0;       // accumulated while disabled
    unsigned char keyState[349] = {};
    unsigned char keySticky[349] = {};
    unsigned char mouseState[8] = {};
    unsigned char mouseSticky[8] = {};
    bool hovered = false;
    // callbacks
    GLFWwindowposfun posCb = nullptr;
    GLFWwindowsizefun sizeCb = nullptr;
    GLFWwindowclosefun closeCb = nullptr;
    GLFWwindowrefreshfun refreshCb = nullptr;
    GLFWwindowfocusfun focusCb = nullptr;
    GLFWwindowiconifyfun iconifyCb = nullptr;
    GLFWwindowmaximizefun maximizeCb = nullptr;
    GLFWframebuffersizefun fbCb = nullptr;
    GLFWwindowcontentscalefun scaleCb = nullptr;
    GLFWkeyfun keyCb = nullptr;
    GLFWcharfun charCb = nullptr;
    GLFWcharmodsfun charModsCb = nullptr;
    GLFWmousebuttonfun mouseCb = nullptr;
    GLFWcursorposfun cursorPosCb = nullptr;
    GLFWcursorenterfun cursorEnterCb = nullptr;
    GLFWscrollfun scrollCb = nullptr;
    GLFWdropfun dropCb = nullptr;
    NSCursor* cursor = nil;
    bool cursorSetByUser = false;
};

static bool gInit = false;
static int gLastError = 0;
static std::string gErrorDesc;
static GLFWerrorfun gErrorCb = nullptr;
static GLFWmonitorfun gMonitorCb = nullptr;
static GLFWjoystickfun gJoystickCb = nullptr;
static GLFWwindow* gCurrent = nullptr;
static std::vector<GLFWwindow*> gWindows;
static std::map<int,int> gHints;
static double gTimeOffset = 0; // CFAbsoluteTime based
static bool gPostedEmpty = false;
static std::string gClipboard;

static double NowSec() {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}
static void SetError(int code, const char* desc) {
    gLastError = code; gErrorDesc = desc ? desc : "";
    if (gErrorCb) gErrorCb(code, gErrorDesc.c_str());
}
static int ModsFromFlags(NSEventModifierFlags f) {
    int m = 0;
    if (f & NSEventModifierFlagShift) m |= GLFW_MOD_SHIFT;
    if (f & NSEventModifierFlagControl) m |= GLFW_MOD_CONTROL;
    if (f & NSEventModifierFlagOption) m |= GLFW_MOD_ALT;
    if (f & NSEventModifierFlagCommand) m |= GLFW_MOD_SUPER;
    if (f & NSEventModifierFlagCapsLock) m |= GLFW_MOD_CAPS_LOCK;
    return m;
}
static void ApplyCursorMode(GLFWwindow* w) {
    if (!w) return;
    bool wantHidden = (w->cursorMode == GLFW_CURSOR_HIDDEN);
    if (wantHidden && !w->cursorHiddenApplied) { [NSCursor hide]; w->cursorHiddenApplied = true; }
    if (!wantHidden && w->cursorHiddenApplied) { [NSCursor unhide]; w->cursorHiddenApplied = false; }
    if (w->cursorMode == GLFW_CURSOR_NORMAL && w->cursor) [w->cursor set];
}
static void SyncSize(GLFWwindow* w, bool fireCb) {
    if (!w || !w->nsWin) return;
    NSRect content = [w->nsWin contentRectForFrameRect:w->nsWin.frame];
    int pw = (int)std::lround(content.size.width);
    int ph = (int)std::lround(content.size.height);
    NSRect backing = [w->view convertRectToBacking:NSMakeRect(0, 0, pw, ph)];
    int fw = (int)std::lround(backing.size.width);
    int fh = (int)std::lround(backing.size.height);
    if (fw <= 0) fw = pw; if (fh <= 0) fh = ph;
    bool sizeChanged = (pw != w->winW || ph != w->winH);
    bool fbChanged = (fw != w->fbW || fh != w->fbH);
    if (!sizeChanged && !fbChanged) return;
    w->winW = pw; w->winH = ph; w->fbW = fw; w->fbH = fh;
    if (w->layer && w->layer.drawableSize.width != (NSUInteger)fw) {
        w->layer.drawableSize = NSMakeSize(fw, fh);
    }
    if (w->tw) TGLMT_ResizeWindow(w->tw, (unsigned)fw, (unsigned)fh);
    if (fireCb) {
        if (sizeChanged && w->sizeCb) w->sizeCb((GLFWwindow*)w, pw, ph);
        if (fbChanged && w->fbCb) w->fbCb((GLFWwindow*)w, fw, fh);
    }
}
static bool IsDisabledMode(GLFWwindow* w) {
    return w && (w->cursorMode == GLFW_CURSOR_DISABLED || w->cursorMode == GLFW_CURSOR_CAPTURED);
}
static void HandleMouseMoved(GLFWwindow* w, NSEvent* e) {
    if (!w) return;
    NSPoint p = [e locationInWindow];
    NSRect bounds = w->view ? w->view.bounds : NSZeroRect;
    double x = p.x;
    double y = bounds.size.height - p.y; // GLFW: origin top-left
    if (IsDisabledMode(w)) {
        double cx = w->winW * 0.5, cy = w->winH * 0.5;
        w->virtX += (x - cx);
        w->virtY += (y - cy);
        // recenter (global coords)
        NSPoint centerWin = NSMakePoint(cx, bounds.size.height - cy);
        NSPoint centerGlobal = [w->nsWin convertPointToScreen:centerWin];
        CGWarpMouseCursorPosition(centerGlobal);
        if (w->cursorPosCb) w->cursorPosCb((GLFWwindow*)w, w->virtX, w->virtY);
        w->curX = w->virtX; w->curY = w->virtY;
        return;
    }
    w->curX = x; w->curY = y;
    if (w->cursorPosCb) w->cursorPosCb((GLFWwindow*)w, x, y);
}

@implementation TGLMTWindow
- (void)sendEvent:(NSEvent*)e {
    GLFWwindow* w = self.gw;
    if (!w) { [super sendEvent:e]; return; }
    NSEventType t = e.type;
    if (t == NSEventTypeKeyDown || t == NSEventTypeKeyUp) {
        int vk = (int)e.keyCode;
        int key = VkToGlfwKey(vk);
        int mods = ModsFromFlags(e.modifierFlags);
        if (w->lockMods) {
            if ([NSEvent modifierFlags] & NSEventModifierFlagCapsLock) mods |= GLFW_MOD_CAPS_LOCK;
        }
        if (key >= 0) {
            int action = (t == NSEventTypeKeyDown) ? (e.isARepeat ? GLFW_REPEAT : GLFW_PRESS) : GLFW_RELEASE;
            if (e.isARepeat) w->keyState[key] = GLFW_PRESS;
            else if (action == GLFW_PRESS) w->keyState[key] = GLFW_PRESS;
            else { w->keyState[key] = GLFW_RELEASE; if (w->stickyKeys) w->keySticky[key] = 1; }
            if (w->keyCb && key >= 0) w->keyCb((GLFWwindow*)w, key, vk, action, mods);
        }
        if (t == NSEventTypeKeyDown && key >= 0) {
            NSString* chars = e.charactersIgnoringModifiers;
            if (chars.length > 0) {
                unichar c = [chars characterAtIndex:0];
                bool printable = (c >= 32 && c != 127 && !(c >= 0xF700 && c <= 0xF8FF));
                if (printable) {
                    if (w->charModsCb) w->charModsCb((GLFWwindow*)w, (unsigned int)c, mods);
                    else if (w->charCb) w->charCb((GLFWwindow*)w, (unsigned int)c);
                }
            }
        }
        return; // GLFW: không để AppKit diễn giải phím
    }
    if (t == NSEventTypeFlagsChanged) {
        int vk = (int)e.keyCode;
        int key = VkToGlfwKey(vk);
        if (key >= 340 && key <= 347) {
            NSEventModifierFlags f = e.modifierFlags;
            bool down = false;
            switch (key) {
                case 340: down = (f & NSEventModifierFlagShift) != 0; break;
                case 344: down = (f & NSEventModifierFlagShift) != 0; break;
                case 341: case 345: down = (f & NSEventModifierFlagControl) != 0; break;
                case 342: case 346: down = (f & NSEventModifierFlagOption) != 0; break;
                case 343: case 347: down = (f & NSEventModifierFlagCommand) != 0; break;
                default: break;
            }
            w->keyState[key] = down ? GLFW_PRESS : GLFW_RELEASE;
            if (!down && w->stickyKeys) w->keySticky[key] = 1;
            if (w->keyCb) w->keyCb((GLFWwindow*)w, key, vk, down ? GLFW_PRESS : GLFW_RELEASE, ModsFromFlags(f));
        }
        return;
    }
    if (t == NSEventTypeLeftMouseDown || t == NSEventTypeRightMouseDown || t == NSEventTypeOtherMouseDown ||
        t == NSEventTypeLeftMouseUp || t == NSEventTypeRightMouseUp || t == NSEventTypeOtherMouseUp) {
        int btn = (int)e.buttonNumber;
        bool down = (t == NSEventTypeLeftMouseDown || t == NSEventTypeRightMouseDown || t == NSEventTypeOtherMouseDown);
        if (btn >= 0 && btn < 8) {
            w->mouseState[btn] = down ? GLFW_PRESS : GLFW_RELEASE;
            if (!down && w->stickyMouse) w->mouseSticky[btn] = 1;
        }
        if (w->mouseCb && btn >= 0) w->mouseCb((GLFWwindow*)w, btn, down ? GLFW_PRESS : GLFW_RELEASE, ModsFromFlags(e.modifierFlags));
        [super sendEvent:e]; // focus/drag hành vi chuẩn
        return;
    }
    if (t == NSEventTypeMouseMoved || t == NSEventTypeLeftMouseDragged ||
        t == NSEventTypeRightMouseDragged || t == NSEventTypeOtherMouseDragged) {
        HandleMouseMoved(w, e);
        return;
    }
    if (t == NSEventTypeScrollWheel) {
        double dx = 0, dy = 0;
        if (e.hasPreciseScrollingDeltas) { dx = e.scrollingDeltaX * 0.1; dy = e.scrollingDeltaY * 0.1; }
        else { dx = e.deltaX; dy = e.deltaY; }
        if ((dx != 0 || dy != 0) && w->scrollCb) w->scrollCb((GLFWwindow*)w, dx, dy);
        return;
    }
    [super sendEvent:e];
}
@end

@implementation TGLMTView
- (BOOL)isFlipped { return YES; }
- (void)mouseEntered:(NSEvent*)e {
    GLFWwindow* w = self.gw;
    if (w && !w->hovered) { w->hovered = true; if (w->cursorEnterCb) w->cursorEnterCb((GLFWwindow*)w, 1); }
}
- (void)mouseExited:(NSEvent*)e {
    GLFWwindow* w = self.gw;
    if (w && w->hovered) { w->hovered = false; if (w->cursorEnterCb) w->cursorEnterCb((GLFWwindow*)w, 0); }
}
@end

@interface TGLMTWindowDelegate : NSObject <NSWindowDelegate>
@property (nonatomic, assign) GLFWwindow* gw;
@end
@implementation TGLMTWindowDelegate
- (BOOL)windowShouldClose:(NSWindow*)sender {
    GLFWwindow* w = self.gw;
    if (!w) return YES;
    if (w->closeCb) {
        if (!w->closeCb((GLFWwindow*)w)) return NO;
    }
    w->shouldClose = true;
    return NO; // GLFW: app tự destroy sau khi thấy shouldClose
}
- (void)windowDidBecomeKey:(NSNotification*)n {
    GLFWwindow* w = self.gw; if (w && w->focusCb) w->focusCb((GLFWwindow*)w, 1);
}
- (void)windowDidResignKey:(NSNotification*)n {
    GLFWwindow* w = self.gw; if (w && w->focusCb) w->focusCb((GLFWwindow*)w, 0);
}
- (void)windowDidMiniaturize:(NSNotification*)n {
    GLFWwindow* w = self.gw; if (w && w->iconifyCb) w->iconifyCb((GLFWwindow*)w, 1);
}
- (void)windowDidDeminiaturize:(NSNotification*)n {
    GLFWwindow* w = self.gw; if (w && w->iconifyCb) w->iconifyCb((GLFWwindow*)w, 0);
}
- (void)windowDidZoom:(NSNotification*)n {
    GLFWwindow* w = self.gw; if (w && w->maximizeCb) w->maximizeCb((GLFWwindow*)w, w->nsWin.isZoomed ? 1 : 0);
}
@end
static TGLMTWindowDelegate* gDelegate = nil; // giữ sống toàn cục (1 cửa sổ chính)

static GLFWwindow* AsWin(GLFWwindow* w) { return w; }
static const char* kErrStr(int code) {
    switch (code) {
        case 0: return "No error";
        case 0x00010001: return "Not initialized";
        case 0x00010002: return "No current context";
        case 0x00010003: return "Invalid enum";
        case 0x00010004: return "Invalid value";
        case 0x00010005: return "Out of memory";
        case 0x00010006: return "API unavailable";
        case 0x00010007: return "Version unavailable";
        case 0x00010008: return "Platform error";
        case 0x00010009: return "Format unavailable";
        case 0x0001000A: return "No window context";
        default: return "Unknown error";
    }
}
static void DefaultHints() {
    gHints.clear();
    gHints[A_FOCUSED] = 1; gHints[A_ICONIFIED] = 0; gHints[A_RESIZABLE] = 1;
    gHints[A_VISIBLE] = 1; gHints[A_DECORATED] = 1; gHints[A_AUTO_ICONIFY] = 1;
    gHints[A_FLOATING] = 0; gHints[A_MAXIMIZED] = 0; gHints[A_CENTER_CURSOR] = 1;
    gHints[A_TRANSPARENT] = 0; gHints[A_FOCUS_ON_SHOW] = 1; gHints[A_MOUSE_PASSTHROUGH] = 0;
    gHints[H_CLIENT_API] = GLFW_OPENGL_API; gHints[H_VERSION_MAJOR] = 1; gHints[H_VERSION_MINOR] = 0;
    gHints[H_OPENGL_FORWARD_COMPAT] = 0; gHints[H_OPENGL_DEBUG] = 0; gHints[H_OPENGL_PROFILE] = 0;
    gHints[H_SCALE_TO_MONITOR] = 0;
}
static void PumpEventsUntilPast() {
    while (true) {
        NSEvent* e = [NSApp nextEventMatchingMask:NSEventMaskAny
                                        untilDate:[NSDate distantPast] inMode:NSDefaultRunLoopMode dequeue:YES];
        if (!e) break;
        [NSApp sendEvent:e];
        [NSApp updateWindows];
    }
}
static void EnsureMonitor() {
    if (gMonitor.screen) return;
    gMonitor.screen = [NSScreen mainScreen];
    if (!gMonitor.screen) return;
    NSRect f = gMonitor.screen.frame;
    gMonitor.mode = { (int)std::lround(f.size.width), (int)std::lround(f.size.height), 8, 8, 8, 60 };
    const char* nm = [[gMonitor.screen localizedName] UTF8String];
    gMonitor.name = nm ? nm : "Display";
}

extern "C" {
// GLFW giữ handle thư viện platform trong 4 biến data này (LWJGL có thể đọc).
void* __glfw_egl_library = nullptr;
void* __glfw_mesa_library = nullptr;
void* __glfw_opengles_library = nullptr;
void* __glfw_vulkan_library = nullptr;

// ---------- lifecycle ----------
int glfwInit(void) {
    if (gInit) return GLFW_TRUE;
    @autoreleasepool {
        if (!NSApp) [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        if (!gDelegate) gDelegate = [[TGLMTWindowDelegate alloc] init];
        EnsureMonitor();
        DefaultHints();
        gTimeOffset = NowSec();
        gInit = true;
    }
    return GLFW_TRUE;
}
void glfwTerminate(void) {
    if (!gInit) return;
    for (int i = (int)gWindows.size() - 1; i >= 0; --i) {
        GLFWwindow* w = gWindows[i];
        if (w->tw) TGLMT_DestroyWindow(w->tw);
        [w->nsWin close];
        delete w;
    }
    gWindows.clear();
    gCurrent = nullptr;
    gInit = false;
}
void glfwGetVersion(int* major, int* minor, int* rev) {
    if (major) *major = 3; if (minor) *minor = 4; if (rev) *rev = 0;
}
const char* glfwGetVersionString(void) { return "3.4.0 TGLMTmacOS (Cocoa+Metal via TGLMT)"; }
int glfwGetPlatform(void) { return GLFW_PLATFORM_COCOA; }
int glfwPlatformSupported(int platform) {
    return (platform == GLFW_PLATFORM_COCOA || platform == GLFW_ANY_PLATFORM) ? GLFW_TRUE : GLFW_FALSE;
}
void glfwInitHint(int hint, int value) { (void)hint; (void)value; }
void glfwInitAllocator(void* allocator) { (void)allocator; } // dùng malloc hệ thống
GLFWerrorfun glfwSetErrorCallback(GLFWerrorfun cb) { auto p = gErrorCb; gErrorCb = cb; return p; }
int glfwGetError(const char** description) {
    int e = gLastError;
    if (description) *description = kErrStr(e);
    gLastError = 0;
    return e;
}

// ---------- hints ----------
void glfwDefaultWindowHints(void) { DefaultHints(); }
void glfwWindowHint(int hint, int value) { gHints[hint] = value; }
void glfwWindowHintString(int hint, const char* value) { (void)hint; (void)value; }

// ---------- window ----------
GLFWwindow* glfwCreateWindow(int width, int height, const char* title,
                             GLFWmonitor* monitor, GLFWwindow* share) {
    if (!gInit) { SetError(0x00010001, "Not initialized"); return nullptr; }
    (void)share;
    @autoreleasepool {
        if (width <= 0) width = 640; if (height <= 0) height = 480;
        NSUInteger style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                           NSWindowStyleMaskMiniaturizable;
        if (gHints[A_RESIZABLE]) style |= NSWindowStyleMaskResizable;
        if (!gHints[A_DECORATED]) style &= ~NSWindowStyleMaskTitled;
        NSRect frame = NSMakeRect(100, 100, width, height);
        TGLMTWindow* win = [[TGLMTWindow alloc] initWithContentRect:frame
                                                          styleMask:style
                                                            backing:NSBackingStoreBuffered
                                                              defer:NO];
        if (!win) { SetError(0x00010005, "Out of memory"); return nullptr; }
        TGLMTView* view = [[TGLMTView alloc] initWithFrame:NSMakeRect(0, 0, width, height)];
        CAMetalLayer* layer = [CAMetalLayer layer];
        layer.device = MTLCreateSystemDefaultDevice();
        layer.pixelFormat = MTLPixelFormatRGBA8Unorm; // shim yêu cầu RGBA8Unorm
        layer.framebufferOnly = NO;
        layer.displaySyncEnabled = YES;
        [view setWantsLayer:YES];
        [view setLayer:layer];
        [win setContentView:view];
        [win setTitle:title ? [NSString stringWithUTF8String:title] : @"Minecraft"];
        [win setReleasedWhenClosed:NO];
        [win setAcceptsMouseMovedEvents:YES];
        if (gDelegate) { gDelegate.gw = nullptr; }
        auto* del = [[TGLMTWindowDelegate alloc] init];
        [win setDelegate:del];
        // tracking area cho cursor enter/exit
        NSTrackingArea* ta = [[NSTrackingArea alloc] initWithRect:view.bounds
                                                           options:(NSTrackingMouseEnteredAndExited |
                                                                    NSTrackingMouseMoved |
                                                                    NSTrackingActiveInKeyWindow)
                                                             owner:view userInfo:nil];
        [view addTrackingArea:ta];
        [win makeFirstResponder:view];

        GLFWwindow* w = new GLFWwindow();
        w->nsWin = win; w->view = view; w->layer = layer;
        win.gw = w; view.gw = w; del.gw = w;
        objc_setAssociatedObject(win, @selector(delegate), del, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        w->savedStyle = style;
        w->savedFrame = win.frame;
        w->winW = width; w->winH = height;
        CGFloat scale = win.backingScaleFactor;
        w->fbW = (int)std::lround(width * scale);
        w->fbH = (int)std::lround(height * scale);
        layer.drawableSize = NSMakeSize(w->fbW, w->fbH);
        w->tw = TGLMT_CreateWindow((unsigned)w->fbW, (unsigned)w->fbH, "apple", 1);
        if (!w->tw) {
            fprintf(stderr, "[glfw-shim] TGLMT_CreateWindow failed (backend apple?)\n");
            [win close]; delete w; return nullptr;
        }
        w->curX = w->virtX = width * 0.5; w->curY = w->virtY = height * 0.5;
        gWindows.push_back(w);
        if (monitor) {
            // fullscreen ngay khi tạo
            EnsureMonitor();
            w->fullscreen = true;
            [win setStyleMask:NSWindowStyleMaskBorderless];
            [win setFrame:gMonitor.screen.frame display:YES];
        }
        if (gHints[A_VISIBLE]) {
            [win orderFront:nil];
            [NSApp activateIgnoringOtherApps:YES];
        }
        SyncSize(w, false);
        return (GLFWwindow*)w;
    }
}
void glfwDestroyWindow(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_);
    if (!w) return;
    if (gCurrent == w) { TGLMT_ClearCurrent(); gCurrent = nullptr; }
    @autoreleasepool {
        if (w->cursorHiddenApplied) { [NSCursor unhide]; w->cursorHiddenApplied = false; }
        if (w->tw) TGLMT_DestroyWindow(w->tw);
        objc_setAssociatedObject(w->nsWin, @selector(delegate), nil, OBJC_ASSOCIATION_ASSIGN);
        [w->nsWin setDelegate:nil];
        [w->nsWin close];
    }
    gWindows.erase(std::remove(gWindows.begin(), gWindows.end(), w), gWindows.end());
    delete w;
}
int glfwWindowShouldClose(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_); return (w && w->shouldClose) ? GLFW_TRUE : GLFW_FALSE;
}
void glfwSetWindowShouldClose(GLFWwindow* win_, int value) {
    GLFWwindow* w = AsWin(win_); if (w) w->shouldClose = (value != 0);
}
void glfwSetWindowTitle(GLFWwindow* win_, const char* title) {
    GLFWwindow* w = AsWin(win_);
    if (w && title) [w->nsWin setTitle:[NSString stringWithUTF8String:title]];
}
void glfwSetWindowIcon(GLFWwindow* win_, int count, const GLFWimage* images) { (void)win_; (void)count; (void)images; }
void glfwSetWindowPos(GLFWwindow* win_, int xpos, int ypos) {
    GLFWwindow* w = AsWin(win_); if (!w) return;
    NSRect f = w->nsWin.frame;
    NSPoint p = [w->nsWin convertPointToScreen:NSMakePoint(xpos, ypos)]; // x,y GLFW origin đáy-trái màn hình ~ AppKit
    (void)p;
    [w->nsWin setFrameOrigin:NSMakePoint(xpos, ypos)];
    (void)f;
}
void glfwGetWindowPos(GLFWwindow* win_, int* xpos, int* ypos) {
    GLFWwindow* w = AsWin(win_);
    int x = 0, y = 0;
    if (w) { NSPoint o = w->nsWin.frame.origin; x = (int)std::lround(o.x); y = (int)std::lround(o.y); }
    if (xpos) *xpos = x; if (ypos) *ypos = y;
}
void glfwGetWindowSize(GLFWwindow* win_, int* width, int* height) {
    GLFWwindow* w = AsWin(win_);
    if (w) SyncSize(w, false);
    if (width) *width = w ? w->winW : 0;
    if (height) *height = w ? w->winH : 0;
}
void glfwGetFramebufferSize(GLFWwindow* win_, int* width, int* height) {
    GLFWwindow* w = AsWin(win_);
    if (w) SyncSize(w, false);
    if (width) *width = w ? w->fbW : 0;
    if (height) *height = w ? w->fbH : 0;
}
void glfwGetWindowFrameSize(GLFWwindow* win_, int* left, int* top, int* right, int* bottom) {
    GLFWwindow* w = AsWin(win_);
    int l = 0, t = 0, r = 0, b = 0;
    if (w) {
        NSRect fr = w->nsWin.frame;
        NSRect cr = [w->nsWin contentRectForFrameRect:fr];
        l = (int)std::lround(cr.origin.x - fr.origin.x);
        b = (int)std::lround(cr.origin.y - fr.origin.y);
        r = (int)std::lround((fr.origin.x + fr.size.width) - (cr.origin.x + cr.size.width));
        t = (int)std::lround((fr.origin.y + fr.size.height) - (cr.origin.y + cr.size.height));
    }
    if (left) *left = l; if (top) *top = t; if (right) *right = r; if (bottom) *bottom = b;
}
void glfwGetWindowContentScale(GLFWwindow* win_, float* xscale, float* yscale) {
    GLFWwindow* w = AsWin(win_);
    float s = w ? (float)w->nsWin.backingScaleFactor : 1.0f;
    if (xscale) *xscale = s; if (yscale) *yscale = s;
}
float glfwGetWindowOpacity(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_); return w ? (float)w->nsWin.alphaValue : 1.0f;
}
void glfwSetWindowOpacity(GLFWwindow* win_, float opacity) {
    GLFWwindow* w = AsWin(win_); if (w) w->nsWin.alphaValue = opacity;
}
int glfwGetWindowAttrib(GLFWwindow* win_, int attrib) {
    GLFWwindow* w = AsWin(win_);
    if (!w) return GLFW_FALSE;
    switch (attrib) {
        case A_RESIZABLE: return (w->nsWin.styleMask & NSWindowStyleMaskResizable) ? 1 : 0;
        case A_VISIBLE: return w->nsWin.isVisible ? 1 : 0;
        case A_FOCUSED: return w->nsWin.isKeyWindow ? 1 : 0;
        case A_ICONIFIED: return w->nsWin.isMiniaturized ? 1 : 0;
        case A_MAXIMIZED: return w->nsWin.isZoomed ? 1 : 0;
        case A_HOVERED: return w->hovered ? 1 : 0;
        case A_FLOATING: return (w->nsWin.level > NSNormalWindowLevel) ? 1 : 0;
        case A_DECORATED: return (w->nsWin.styleMask & NSWindowStyleMaskTitled) ? 1 : 0;
        case A_AUTO_ICONIFY: return 1;
        case A_FOCUS_ON_SHOW: return 1;
        case A_MOUSE_PASSTHROUGH: return 0;
        case A_POSITION_X: return (int)std::lround(w->nsWin.frame.origin.x);
        case A_POSITION_Y: return (int)std::lround(w->nsWin.frame.origin.y);
        default: return GLFW_FALSE;
    }
}
void glfwSetWindowAttrib(GLFWwindow* win_, int attrib, int value) {
    GLFWwindow* w = AsWin(win_); if (!w) return;
    NSUInteger m = w->nsWin.styleMask;
    if (attrib == A_RESIZABLE) m = value ? (m | NSWindowStyleMaskResizable) : (m & ~NSWindowStyleMaskResizable);
    if (attrib == A_DECORATED) m = value ? (m | NSWindowStyleMaskTitled) : (m & ~NSWindowStyleMaskTitled);
    [w->nsWin setStyleMask:m];
}
void glfwSetWindowMonitor(GLFWwindow* win_, GLFWmonitor* monitor, int xpos, int ypos,
                          int width, int height, int refreshRate) {
    (void)refreshRate;
    GLFWwindow* w = AsWin(win_); if (!w) return;
    @autoreleasepool {
        if (monitor) {
            EnsureMonitor();
            w->savedFrame = w->nsWin.frame;
            w->savedStyle = w->nsWin.styleMask;
            w->fullscreen = true;
            [w->nsWin setStyleMask:NSWindowStyleMaskBorderless];
            [w->nsWin setFrame:gMonitor.screen.frame display:YES];
        } else {
            w->fullscreen = false;
            [w->nsWin setStyleMask:w->savedStyle ? w->savedStyle : (NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskResizable)];
            NSRect saved = w->savedFrame;
            if (width > 0 && height > 0) {
                NSRect cr = NSMakeRect(0, 0, width, height);
                NSRect fr = [w->nsWin frameRectForContentRect:cr];
                fr.origin = NSMakePoint(xpos, ypos);
                [w->nsWin setFrame:fr display:YES];
            } else if (saved.size.width > 0) {
                [w->nsWin setFrame:saved display:YES];
            }
        }
        SyncSize(w, true);
    }
}
GLFWmonitor* glfwGetWindowMonitor(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_);
    if (w && w->fullscreen) { EnsureMonitor(); return (GLFWmonitor*)&gMonitor; }
    return nullptr;
}
void glfwShowWindow(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_); if (!w) return;
    [w->nsWin orderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
}
void glfwHideWindow(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_); if (w) [w->nsWin orderOut:nil];
}
void glfwIconifyWindow(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_); if (w) [w->nsWin performMiniaturize:nil];
}
void glfwRestoreWindow(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_); if (w) [w->nsWin deminiaturize:nil];
}
void glfwMaximizeWindow(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_); if (w && !w->nsWin.isZoomed) [w->nsWin zoom:nil];
}
void glfwFocusWindow(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_);
    if (w) { [w->nsWin makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES]; }
}
void glfwRequestWindowAttention(GLFWwindow* win_) {
    (void)win_; [NSApp requestUserAttention:NSCriticalRequest];
}
void* glfwGetWindowUserPointer(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_); return w ? w->userPtr : nullptr;
}
void glfwSetWindowUserPointer(GLFWwindow* win_, void* p) {
    GLFWwindow* w = AsWin(win_); if (w) w->userPtr = p;
}
void glfwSetWindowSize(GLFWwindow* win_, int width, int height) {
    GLFWwindow* w = AsWin(win_); if (!w) return;
    NSRect cr = NSMakeRect(0, 0, width, height);
    NSRect fr = [w->nsWin frameRectForContentRect:cr];
    [w->nsWin setFrame:fr display:YES];
    SyncSize(w, true);
}
void glfwSetWindowSizeLimits(GLFWwindow* win_, int minw, int minh, int maxw, int maxh) {
    GLFWwindow* w = AsWin(win_); (void)minw; (void)minh; (void)maxw; (void)maxh;
    if (w) { /* giới hạn tối thiểu cơ bản để tránh cửa sổ 0px */ }
}
void glfwSetWindowAspectRatio(GLFWwindow* win_, int numer, int denom) { (void)win_; (void)numer; (void)denom; }

// ---------- context / present ----------
void glfwMakeContextCurrent(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_);
    if (!w) { TGLMT_ClearCurrent(); gCurrent = nullptr; return; }
    if (!w->tw) { SetError(0x0001000A, "No window context"); return; }
    TGLMT_MakeCurrent(w->tw);
    gCurrent = w;
}
GLFWwindow* glfwGetCurrentContext(void) { return (GLFWwindow*)gCurrent; }
void glfwSwapBuffers(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_);
    if (!w || !w->tw) return;
    TGLMT_SwapBuffers(w->tw, (__bridge void*)w->layer);
}
void glfwSwapInterval(int interval) { TGLMT_SwapInterval(interval); }
int glfwExtensionSupported(const char* extension) {
    (void)extension;
    return GLFW_FALSE; // MC kiểm tra qua GL capabilities thay thế
}
void* glfwGetProcAddress(const char* procname) {
    if (!procname) return nullptr;
    void* p = TGLMT_GetProcAddress(procname);
    if (p) return p;
    // fallback: symbol thật của hệ thống (hiếm khi LWJGL hỏi ngoài gl*)
    p = dlsym(RTLD_DEFAULT, procname);
    return p;
}

// ---------- events ----------
void glfwPollEvents(void) {
    @autoreleasepool {
        PumpEventsUntilPast();
        for (auto* w : gWindows) SyncSize(w, true);
        gPostedEmpty = false;
    }
}
void glfwWaitEvents(void) {
    @autoreleasepool {
        while (true) {
            PumpEventsUntilPast();
            for (auto* w : gWindows) SyncSize(w, true);
            if (gPostedEmpty) { gPostedEmpty = false; return; }
            NSEvent* e = [NSApp nextEventMatchingMask:NSEventMaskAny
                                            untilDate:[NSDate dateWithTimeIntervalSinceNow:0.01]
                                              inMode:NSDefaultRunLoopMode dequeue:YES];
            if (e) { [NSApp sendEvent:e]; [NSApp updateWindows]; return; }
        }
    }
}
void glfwWaitEventsTimeout(double timeout) {
    @autoreleasepool {
        double end = NowSec() + timeout;
        while (true) {
            PumpEventsUntilPast();
            for (auto* w : gWindows) SyncSize(w, true);
            if (gPostedEmpty) { gPostedEmpty = false; return; }
            if (NowSec() >= end) return;
            NSEvent* e = [NSApp nextEventMatchingMask:NSEventMaskAny
                                            untilDate:[NSDate dateWithTimeIntervalSinceNow:0.005]
                                              inMode:NSDefaultRunLoopMode dequeue:YES];
            if (e) { [NSApp sendEvent:e]; [NSApp updateWindows]; return; }
        }
    }
}
void glfwPostEmptyEvent(void) { gPostedEmpty = true; }

// ---------- input ----------
int glfwGetKey(GLFWwindow* win_, int key) {
    GLFWwindow* w = AsWin(win_);
    if (!w || key < 0 || key > 348) return GLFW_RELEASE;
    if (w->keySticky[key]) { w->keySticky[key] = 0; return GLFW_PRESS; }
    return w->keyState[key];
}
int glfwGetMouseButton(GLFWwindow* win_, int button) {
    GLFWwindow* w = AsWin(win_);
    if (!w || button < 0 || button > 7) return GLFW_RELEASE;
    if (w->mouseSticky[button]) { w->mouseSticky[button] = 0; return GLFW_PRESS; }
    return w->mouseState[button];
}
void glfwGetCursorPos(GLFWwindow* win_, double* xpos, double* ypos) {
    GLFWwindow* w = AsWin(win_);
    double x = w ? w->curX : 0, y = w ? w->curY : 0;
    if (xpos) *xpos = x; if (ypos) *ypos = y;
}
void glfwSetCursorPos(GLFWwindow* win_, double xpos, double ypos) {
    GLFWwindow* w = AsWin(win_); if (!w) return;
    @autoreleasepool {
        // GLFW: origin góc trái-trên, y xuống. AppKit window: origin đáy-trái, y lên.
        NSPoint winPt = NSMakePoint(xpos, w->winH - ypos);
        NSPoint global = [w->nsWin convertPointToScreen:winPt];
        CGWarpMouseCursorPosition(global);
        w->curX = xpos; w->curY = ypos;
        if (IsDisabledMode(w)) { w->virtX = xpos; w->virtY = ypos; }
    }
}
void glfwSetInputMode(GLFWwindow* win_, int mode, int value) {
    GLFWwindow* w = AsWin(win_); if (!w) return;
    switch (mode) {
        case GLFW_CURSOR:
            w->cursorMode = value;
            if (IsDisabledMode(w)) {
                w->virtX = w->curX; w->virtY = w->curY;
                //warp về giữa để bắt đầu tích luỹ delta
                glfwSetCursorPos((GLFWwindow*)w, w->winW * 0.5, w->winH * 0.5);
                w->virtX = w->curX; w->virtY = w->curY;
            }
            ApplyCursorMode(w);
            break;
        case GLFW_STICKY_KEYS: w->stickyKeys = (value != 0); break;
        case GLFW_STICKY_MOUSE_BUTTONS: w->stickyMouse = (value != 0); break;
        case GLFW_LOCK_KEY_MODS: w->lockMods = (value != 0); break;
        case GLFW_RAW_MOUSE_MOTION: w->rawMotion = (value != 0); break;
        default: SetError(0x00010003, "Invalid enum"); break;
    }
}
int glfwGetInputMode(GLFWwindow* win_, int mode) {
    GLFWwindow* w = AsWin(win_); if (!w) return 0;
    switch (mode) {
        case GLFW_CURSOR: return w->cursorMode;
        case GLFW_STICKY_KEYS: return w->stickyKeys ? 1 : 0;
        case GLFW_STICKY_MOUSE_BUTTONS: return w->stickyMouse ? 1 : 0;
        case GLFW_LOCK_KEY_MODS: return w->lockMods ? 1 : 0;
        case GLFW_RAW_MOUSE_MOTION: return GLFW_FALSE;
        default: return 0;
    }
}
int glfwRawMouseMotionSupported(void) { return GLFW_FALSE; }
const char* glfwGetKeyName(int key) {
    const char* n = GlfwKeyName(key);
    return (n && n[0]) ? n : nullptr;
}
int glfwGetKeyScancode(int key) { return GlfwKeyToVk(key); }
void glfwSetClipboardString(GLFWwindow* win_, const char* string) {
    (void)win_; gClipboard = string ? string : "";
    @autoreleasepool {
        NSPasteboard* pb = [NSPasteboard generalPasteboard];
        [pb clearContents];
        if (string) [pb setString:[NSString stringWithUTF8String:string] forType:NSPasteboardTypeString];
    }
}
const char* glfwGetClipboardString(GLFWwindow* win_) {
    (void)win_;
    @autoreleasepool {
        NSPasteboard* pb = [NSPasteboard generalPasteboard];
        NSString* s = [pb stringForType:NSPasteboardTypeString];
        gClipboard = s ? [s UTF8String] : "";
    }
    return gClipboard.c_str();
}

// callbacks setters (trả callback trước đó)
GLFWkeyfun glfwSetKeyCallback(GLFWwindow* w_, GLFWkeyfun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->keyCb; w->keyCb = cb; return p; }
GLFWcharfun glfwSetCharCallback(GLFWwindow* w_, GLFWcharfun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->charCb; w->charCb = cb; return p; }
GLFWcharmodsfun glfwSetCharModsCallback(GLFWwindow* w_, GLFWcharmodsfun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->charModsCb; w->charModsCb = cb; return p; }
GLFWmousebuttonfun glfwSetMouseButtonCallback(GLFWwindow* w_, GLFWmousebuttonfun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->mouseCb; w->mouseCb = cb; return p; }
GLFWcursorposfun glfwSetCursorPosCallback(GLFWwindow* w_, GLFWcursorposfun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->cursorPosCb; w->cursorPosCb = cb; return p; }
GLFWcursorenterfun glfwSetCursorEnterCallback(GLFWwindow* w_, GLFWcursorenterfun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->cursorEnterCb; w->cursorEnterCb = cb; return p; }
GLFWscrollfun glfwSetScrollCallback(GLFWwindow* w_, GLFWscrollfun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->scrollCb; w->scrollCb = cb; return p; }
GLFWdropfun glfwSetDropCallback(GLFWwindow* w_, GLFWdropfun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->dropCb; w->dropCb = cb; return p; }
GLFWwindowposfun glfwSetWindowPosCallback(GLFWwindow* w_, GLFWwindowposfun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->posCb; w->posCb = cb; return p; }
GLFWwindowsizefun glfwSetWindowSizeCallback(GLFWwindow* w_, GLFWwindowsizefun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->sizeCb; w->sizeCb = cb; return p; }
GLFWwindowclosefun glfwSetWindowCloseCallback(GLFWwindow* w_, GLFWwindowclosefun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->closeCb; w->closeCb = cb; return p; }
GLFWwindowrefreshfun glfwSetWindowRefreshCallback(GLFWwindow* w_, GLFWwindowrefreshfun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->refreshCb; w->refreshCb = cb; return p; }
GLFWwindowfocusfun glfwSetWindowFocusCallback(GLFWwindow* w_, GLFWwindowfocusfun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->focusCb; w->focusCb = cb; return p; }
GLFWwindowiconifyfun glfwSetWindowIconifyCallback(GLFWwindow* w_, GLFWwindowiconifyfun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->iconifyCb; w->iconifyCb = cb; return p; }
GLFWwindowmaximizefun glfwSetWindowMaximizeCallback(GLFWwindow* w_, GLFWwindowmaximizefun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->maximizeCb; w->maximizeCb = cb; return p; }
GLFWframebuffersizefun glfwSetFramebufferSizeCallback(GLFWwindow* w_, GLFWframebuffersizefun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->fbCb; w->fbCb = cb; return p; }
GLFWwindowcontentscalefun glfwSetWindowContentScaleCallback(GLFWwindow* w_, GLFWwindowcontentscalefun cb) { auto* w = AsWin(w_); if (!w) return nullptr; auto p = w->scaleCb; w->scaleCb = cb; return p; }
GLFWmonitorfun glfwSetMonitorCallback(GLFWmonitorfun cb) { auto p = gMonitorCb; gMonitorCb = cb; return p; }
GLFWjoystickfun glfwSetJoystickCallback(GLFWjoystickfun cb) { auto p = gJoystickCb; gJoystickCb = cb; return p; }

// ---------- cursor ----------
GLFWcursor* glfwCreateCursor(const GLFWimage* image, int xhot, int yhot) {
    (void)image; (void)xhot; (void)yhot;
    auto* c = new GLFWcursor();
    (void)c;
    return (GLFWcursor*)c;
}
GLFWcursor* glfwCreateStandardCursor(int shape) {
    auto* c = new GLFWcursor();
    (void)shape; (void)c;
    return (GLFWcursor*)c;
}
void glfwDestroyCursor(GLFWcursor* cursor) { delete cursor; }
void glfwSetCursor(GLFWwindow* win_, GLFWcursor* cursor) {
    GLFWwindow* w = AsWin(win_); if (!w) return;
    w->cursor = nil; w->cursorSetByUser = (cursor != nullptr);
    if (w->cursorMode == GLFW_CURSOR_NORMAL) [[NSCursor arrowCursor] set];
}

// ---------- time ----------
double glfwGetTime(void) { return NowSec() - gTimeOffset; }
void glfwSetTime(double time) { gTimeOffset = NowSec() - time; }
uint64_t glfwGetTimerValue(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}
uint64_t glfwGetTimerFrequency(void) { return 1000000000ull; }

// ---------- monitor ----------
GLFWmonitor* glfwGetPrimaryMonitor(void) { EnsureMonitor(); return (GLFWmonitor*)&gMonitor; }
GLFWmonitor** glfwGetMonitors(int* count) {
    static GLFWmonitor* arr[1];
    EnsureMonitor();
    arr[0] = (GLFWmonitor*)&gMonitor;
    if (count) *count = 1;
    return arr;
}
void glfwGetMonitorPos(GLFWmonitor* monitor, int* xpos, int* ypos) {
    (void)monitor; if (xpos) *xpos = 0; if (ypos) *ypos = 0;
}
void glfwGetMonitorWorkarea(GLFWmonitor* monitor, int* xpos, int* ypos, int* width, int* height) {
    EnsureMonitor(); (void)monitor;
    NSRect f = gMonitor.screen ? gMonitor.screen.visibleFrame : NSMakeRect(0, 0, 1920, 1080);
    if (xpos) *xpos = (int)std::lround(f.origin.x);
    if (ypos) *ypos = (int)std::lround(f.origin.y);
    if (width) *width = (int)std::lround(f.size.width);
    if (height) *height = (int)std::lround(f.size.height);
}
void glfwGetMonitorPhysicalSize(GLFWmonitor* monitor, int* widthMM, int* heightMM) {
    EnsureMonitor(); (void)monitor;
    // xấp xỉ 96 DPI
    if (widthMM) *widthMM = (int)std::lround(gMonitor.mode.width * 25.4 / 96.0);
    if (heightMM) *heightMM = (int)std::lround(gMonitor.mode.height * 25.4 / 96.0);
}
void glfwGetMonitorContentScale(GLFWmonitor* monitor, float* xscale, float* yscale) {
    EnsureMonitor(); (void)monitor;
    float s = gMonitor.screen ? (float)gMonitor.screen.backingScaleFactor : 1.0f;
    if (xscale) *xscale = s; if (yscale) *yscale = s;
}
const char* glfwGetMonitorName(GLFWmonitor* monitor) {
    EnsureMonitor(); (void)monitor; return gMonitor.name.c_str();
}
void glfwSetGamma(GLFWmonitor* monitor, float gamma) { (void)monitor; (void)gamma; }
const GLFWgammaramp* glfwGetGammaRamp(GLFWmonitor* monitor) {
    (void)monitor;
    static unsigned short ramp[256];
    static GLFWgammaramp gr{};
    for (int i = 0; i < 256; ++i) ramp[i] = (unsigned short)(i * 257);
    gr.red = ramp; gr.green = ramp; gr.blue = ramp; gr.width = 256;
    return &gr;
}
void glfwSetGammaRamp(GLFWmonitor* monitor, const GLFWgammaramp* ramp) { (void)monitor; (void)ramp; }
const GLFWvidmode* glfwGetVideoMode(GLFWmonitor* monitor) {
    EnsureMonitor(); (void)monitor; return &gMonitor.mode;
}
const GLFWvidmode* glfwGetVideoModes(GLFWmonitor* monitor, int* count) {
    EnsureMonitor(); (void)monitor;
    static GLFWvidmode modes[1];
    modes[0] = gMonitor.mode;
    if (count) *count = 1;
    return modes;
}
void glfwSetMonitorUserPointer(GLFWmonitor* monitor, void* p) { if (monitor) ((GLFWmonitor*)monitor)->userPtr = p; }
void* glfwGetMonitorUserPointer(GLFWmonitor* monitor) { return monitor ? ((GLFWmonitor*)monitor)->userPtr : nullptr; }

// ---------- joystick/gamepad (stub: không có thiết bị) ----------
int glfwJoystickPresent(int jid) { (void)jid; return GLFW_FALSE; }
int glfwJoystickIsGamepad(int jid) { (void)jid; return GLFW_FALSE; }
const char* glfwGetJoystickName(int jid) { (void)jid; return nullptr; }
const char* glfwGetJoystickGUID(int jid) { (void)jid; return nullptr; }
void glfwSetJoystickUserPointer(int jid, void* p) { (void)jid; (void)p; }
void* glfwGetJoystickUserPointer(int jid) { (void)jid; return nullptr; }
float* glfwGetJoystickAxes(int jid, int* count) { (void)jid; if (count) *count = 0; return nullptr; }
unsigned char* glfwGetJoystickButtons(int jid, int* count) { (void)jid; if (count) *count = 0; return nullptr; }
unsigned char* glfwGetJoystickHats(int jid, int* count) { (void)jid; if (count) *count = 0; return nullptr; }
int glfwGetGamepadState(int jid, GLFWgamepadstate* state) { (void)jid; (void)state; return GLFW_FALSE; }
const char* glfwGetGamepadName(int jid) { (void)jid; return nullptr; }
int glfwUpdateGamepadMappings(const char* string) { (void)string; return GLFW_FALSE; }

// ---------- vulkan / egl / osmesa / cocoa (stub) ----------
void glfwInitVulkanLoader(void* loader) { (void)loader; }
int glfwVulkanSupported(void) { return GLFW_FALSE; }
const char** glfwGetRequiredInstanceExtensions(unsigned int* count) { if (count) *count = 0; return nullptr; }
int glfwCreateWindowSurface(void* instance, GLFWwindow* window, const void* allocator, unsigned long long* surface) {
    (void)instance; (void)window; (void)allocator; if (surface) *surface = 0;
    SetError(0x0001000E, "Platform unavailable"); return 0;
}
int glfwGetPhysicalDevicePresentationSupport(void* instance, void* device, unsigned int queuefamily) {
    (void)instance; (void)device; (void)queuefamily; return GLFW_FALSE;
}
void* glfwGetInstanceProcAddress(void* instance, const char* procname) { (void)instance; (void)procname; return nullptr; }
void* glfwGetEGLDisplay(void) { return nullptr; }
void* glfwGetEGLContext(GLFWwindow* window) { (void)window; return nullptr; }
void* glfwGetEGLSurface(GLFWwindow* window) { (void)window; return nullptr; }
void* glfwGetEGLConfig(GLFWwindow* window) { (void)window; return nullptr; }
struct GLFWosmesacontext;
void* glfwGetOSMesaContext(GLFWwindow* window) { (void)window; return nullptr; }
int glfwGetOSMesaColorBuffer(GLFWwindow* window, int* width, int* height, int* format, void** buffer) {
    (void)window; (void)width; (void)height; (void)format; (void)buffer; return 0;
}
int glfwGetOSMesaDepthBuffer(GLFWwindow* window, int* width, int* height, int* bytesPerValue, void** buffer) {
    (void)window; (void)width; (void)height; (void)bytesPerValue; (void)buffer; return 0;
}
void* glfwGetNSGLContext(GLFWwindow* window) { (void)window; return nullptr; }
void* glfwGetCocoaWindow(GLFWwindow* win_) {
    GLFWwindow* w = AsWin(win_); return w ? (__bridge void*)w->nsWin : nullptr;
}
void* glfwGetCocoaMonitor(GLFWmonitor* monitor) {
    EnsureMonitor(); (void)monitor;
    return gMonitor.screen ? (__bridge void*)gMonitor.screen : nullptr;
}

} // extern "C"
