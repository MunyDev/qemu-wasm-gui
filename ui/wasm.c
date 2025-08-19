#include "qemu/osdep.h"
#include "qemu/typedefs.h"

#include "qemu/thread.h"

#include "qemu/compiler.h"
#include "qemu/cutils.h"
#include "qemu/module.h"

#include "qemu/queue.h"
#include "ui/console.h"
#include "ui/kbd-state.h"
#include "ui/surface.h"
#include <SDL2/SDL_pixels.h>
#include <SDL2/SDL_scancode.h>
#include <SDL2/SDL_surface.h>

#include "glib-2.0/glib.h"
#include "glib-2.0/glib/gqueue.h"
#include <emscripten.h>
#include <emscripten/dom_pk_codes.h>
#include <emscripten/html5.h>
#include <emscripten/proxying.h>
#include <emscripten/threading.h>

#include <string.h>

// struct QemuDisplay {
//     DisplayType type;
//     void (*early_init)(DisplayOptions *opts);
//     void (*init)(DisplayState *ds, DisplayOptions *opts);
//     const char *vc;
// }
//
//  void (*dpy_gfx_update)(DisplayChangeListener *dcl,
//                            int x, int y, int w, int h);
static GQueue *ququ;
typedef struct WasmConsole {
  DisplaySurface *surface;
  char *randStr;
  size_t len;
  DisplayChangeListener dcl;
  struct QKbdState *kbdState;
  bool evtListenerSet;
} WasmConsole;
struct MainThreadSwitchTrampolineData {
  struct DisplayChangeListener *dcl;
  struct DisplaySurface *surface;
  struct WasmConsole *console;
};
struct MainThreadUpdateRequest {
  struct WasmConsole *wasmConsole;
  int x, y, w, h;
  void *pixelData;
};
static const SDL_Scancode emscripten_scancode_table[] = {
    /* 0x00 "Unidentified"   */ SDL_SCANCODE_UNKNOWN,
    /* 0x01 "Escape"         */ SDL_SCANCODE_ESCAPE,
    /* 0x02 "Digit0"         */ SDL_SCANCODE_0,
    /* 0x03 "Digit1"         */ SDL_SCANCODE_1,
    /* 0x04 "Digit2"         */ SDL_SCANCODE_2,
    /* 0x05 "Digit3"         */ SDL_SCANCODE_3,
    /* 0x06 "Digit4"         */ SDL_SCANCODE_4,
    /* 0x07 "Digit5"         */ SDL_SCANCODE_5,
    /* 0x08 "Digit6"         */ SDL_SCANCODE_6,
    /* 0x09 "Digit7"         */ SDL_SCANCODE_7,
    /* 0x0A "Digit8"         */ SDL_SCANCODE_8,
    /* 0x0B "Digit9"         */ SDL_SCANCODE_9,
    /* 0x0C "Minus"          */ SDL_SCANCODE_MINUS,
    /* 0x0D "Equal"          */ SDL_SCANCODE_EQUALS,
    /* 0x0E "Backspace"      */ SDL_SCANCODE_BACKSPACE,
    /* 0x0F "Tab"            */ SDL_SCANCODE_TAB,
    /* 0x10 "KeyQ"           */ SDL_SCANCODE_Q,
    /* 0x11 "KeyW"           */ SDL_SCANCODE_W,
    /* 0x12 "KeyE"           */ SDL_SCANCODE_E,
    /* 0x13 "KeyR"           */ SDL_SCANCODE_R,
    /* 0x14 "KeyT"           */ SDL_SCANCODE_T,
    /* 0x15 "KeyY"           */ SDL_SCANCODE_Y,
    /* 0x16 "KeyU"           */ SDL_SCANCODE_U,
    /* 0x17 "KeyI"           */ SDL_SCANCODE_I,
    /* 0x18 "KeyO"           */ SDL_SCANCODE_O,
    /* 0x19 "KeyP"           */ SDL_SCANCODE_P,
    /* 0x1A "BracketLeft"    */ SDL_SCANCODE_LEFTBRACKET,
    /* 0x1B "BracketRight"   */ SDL_SCANCODE_RIGHTBRACKET,
    /* 0x1C "Enter"          */ SDL_SCANCODE_RETURN,
    /* 0x1D "ControlLeft"    */ SDL_SCANCODE_LCTRL,
    /* 0x1E "KeyA"           */ SDL_SCANCODE_A,
    /* 0x1F "KeyS"           */ SDL_SCANCODE_S,
    /* 0x20 "KeyD"           */ SDL_SCANCODE_D,
    /* 0x21 "KeyF"           */ SDL_SCANCODE_F,
    /* 0x22 "KeyG"           */ SDL_SCANCODE_G,
    /* 0x23 "KeyH"           */ SDL_SCANCODE_H,
    /* 0x24 "KeyJ"           */ SDL_SCANCODE_J,
    /* 0x25 "KeyK"           */ SDL_SCANCODE_K,
    /* 0x26 "KeyL"           */ SDL_SCANCODE_L,
    /* 0x27 "Semicolon"      */ SDL_SCANCODE_SEMICOLON,
    /* 0x28 "Quote"          */ SDL_SCANCODE_APOSTROPHE,
    /* 0x29 "Backquote"      */ SDL_SCANCODE_GRAVE,
    /* 0x2A "ShiftLeft"      */ SDL_SCANCODE_LSHIFT,
    /* 0x2B "Backslash"      */ SDL_SCANCODE_BACKSLASH,
    /* 0x2C "KeyZ"           */ SDL_SCANCODE_Z,
    /* 0x2D "KeyX"           */ SDL_SCANCODE_X,
    /* 0x2E "KeyC"           */ SDL_SCANCODE_C,
    /* 0x2F "KeyV"           */ SDL_SCANCODE_V,
    /* 0x30 "KeyB"           */ SDL_SCANCODE_B,
    /* 0x31 "KeyN"           */ SDL_SCANCODE_N,
    /* 0x32 "KeyM"           */ SDL_SCANCODE_M,
    /* 0x33 "Comma"          */ SDL_SCANCODE_COMMA,
    /* 0x34 "Period"         */ SDL_SCANCODE_PERIOD,
    /* 0x35 "Slash"          */ SDL_SCANCODE_SLASH,
    /* 0x36 "ShiftRight"     */ SDL_SCANCODE_RSHIFT,
    /* 0x37 "NumpadMultiply" */ SDL_SCANCODE_KP_MULTIPLY,
    /* 0x38 "AltLeft"        */ SDL_SCANCODE_LALT,
    /* 0x39 "Space"          */ SDL_SCANCODE_SPACE,
    /* 0x3A "CapsLock"       */ SDL_SCANCODE_CAPSLOCK,
    /* 0x3B "F1"             */ SDL_SCANCODE_F1,
    /* 0x3C "F2"             */ SDL_SCANCODE_F2,
    /* 0x3D "F3"             */ SDL_SCANCODE_F3,
    /* 0x3E "F4"             */ SDL_SCANCODE_F4,
    /* 0x3F "F5"             */ SDL_SCANCODE_F5,
    /* 0x40 "F6"             */ SDL_SCANCODE_F6,
    /* 0x41 "F7"             */ SDL_SCANCODE_F7,
    /* 0x42 "F8"             */ SDL_SCANCODE_F8,
    /* 0x43 "F9"             */ SDL_SCANCODE_F9,
    /* 0x44 "F10"            */ SDL_SCANCODE_F10,
    /* 0x45 "Pause"          */ SDL_SCANCODE_PAUSE,
    /* 0x46 "ScrollLock"     */ SDL_SCANCODE_SCROLLLOCK,
    /* 0x47 "Numpad7"        */ SDL_SCANCODE_KP_7,
    /* 0x48 "Numpad8"        */ SDL_SCANCODE_KP_8,
    /* 0x49 "Numpad9"        */ SDL_SCANCODE_KP_9,
    /* 0x4A "NumpadSubtract" */ SDL_SCANCODE_KP_MINUS,
    /* 0x4B "Numpad4"        */ SDL_SCANCODE_KP_4,
    /* 0x4C "Numpad5"        */ SDL_SCANCODE_KP_5,
    /* 0x4D "Numpad6"        */ SDL_SCANCODE_KP_6,
    /* 0x4E "NumpadAdd"      */ SDL_SCANCODE_KP_PLUS,
    /* 0x4F "Numpad1"        */ SDL_SCANCODE_KP_1,
    /* 0x50 "Numpad2"        */ SDL_SCANCODE_KP_2,
    /* 0x51 "Numpad3"        */ SDL_SCANCODE_KP_3,
    /* 0x52 "Numpad0"        */ SDL_SCANCODE_KP_0,
    /* 0x53 "NumpadDecimal"  */ SDL_SCANCODE_KP_PERIOD,
    /* 0x54 "PrintScreen"    */ SDL_SCANCODE_PRINTSCREEN,
    /* 0x55                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x56 "IntlBackslash"  */ SDL_SCANCODE_NONUSBACKSLASH,
    /* 0x57 "F11"            */ SDL_SCANCODE_F11,
    /* 0x58 "F12"            */ SDL_SCANCODE_F12,
    /* 0x59 "NumpadEqual"    */ SDL_SCANCODE_KP_EQUALS,
    /* 0x5A                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x5B                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x5C                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x5D                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x5E                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x5F                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x60                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x61                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x62                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x63                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x64 "F13"            */ SDL_SCANCODE_F13,
    /* 0x65 "F14"            */ SDL_SCANCODE_F14,
    /* 0x66 "F15"            */ SDL_SCANCODE_F15,
    /* 0x67 "F16"            */ SDL_SCANCODE_F16,
    /* 0x68 "F17"            */ SDL_SCANCODE_F17,
    /* 0x69 "F18"            */ SDL_SCANCODE_F18,
    /* 0x6A "F19"            */ SDL_SCANCODE_F19,
    /* 0x6B "F20"            */ SDL_SCANCODE_F20,
    /* 0x6C "F21"            */ SDL_SCANCODE_F21,
    /* 0x6D "F22"            */ SDL_SCANCODE_F22,
    /* 0x6E "F23"            */ SDL_SCANCODE_F23,
    /* 0x6F                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x70 "KanaMode"       */ SDL_SCANCODE_INTERNATIONAL2,
    /* 0x71 "Lang2"          */ SDL_SCANCODE_LANG2,
    /* 0x72 "Lang1"          */ SDL_SCANCODE_LANG1,
    /* 0x73 "IntlRo"         */ SDL_SCANCODE_INTERNATIONAL1,
    /* 0x74                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x75                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x76 "F24"            */ SDL_SCANCODE_F24,
    /* 0x77                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x78                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x79 "Convert"        */ SDL_SCANCODE_INTERNATIONAL4,
    /* 0x7A                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x7B "NonConvert"     */ SDL_SCANCODE_INTERNATIONAL5,
    /* 0x7C                  */ SDL_SCANCODE_UNKNOWN,
    /* 0x7D "IntlYen"        */ SDL_SCANCODE_INTERNATIONAL3,
    /* 0x7E "NumpadComma"    */ SDL_SCANCODE_KP_COMMA};

static SDL_Scancode Emscripten_MapScanCode(const char *code) {
  const DOM_PK_CODE_TYPE pk_code = emscripten_compute_dom_pk_code(code);
  if (pk_code < SDL_arraysize(emscripten_scancode_table)) {
    return emscripten_scancode_table[pk_code];
  }

  switch (pk_code) {
  case DOM_PK_PASTE:
    return SDL_SCANCODE_PASTE;
  case DOM_PK_MEDIA_TRACK_PREVIOUS:
    return SDL_SCANCODE_MEDIASELECT;
  case DOM_PK_CUT:
    return SDL_SCANCODE_CUT;
  case DOM_PK_COPY:
    return SDL_SCANCODE_COPY;
  case DOM_PK_MEDIA_TRACK_NEXT:
    return SDL_SCANCODE_MEDIASELECT;
  case DOM_PK_NUMPAD_ENTER:
    return SDL_SCANCODE_KP_ENTER;
  case DOM_PK_CONTROL_RIGHT:
    return SDL_SCANCODE_RCTRL;
  case DOM_PK_AUDIO_VOLUME_MUTE:
    return SDL_SCANCODE_MUTE;
  case DOM_PK_MEDIA_PLAY_PAUSE:
    return SDL_SCANCODE_PAUSE;
  case DOM_PK_MEDIA_STOP:
    return SDL_SCANCODE_MEDIASELECT;
  case DOM_PK_EJECT:
    return SDL_SCANCODE_MEDIASELECT;
  case DOM_PK_AUDIO_VOLUME_DOWN:
    return SDL_SCANCODE_VOLUMEDOWN;
  case DOM_PK_AUDIO_VOLUME_UP:
    return SDL_SCANCODE_VOLUMEUP;
  case DOM_PK_BROWSER_HOME:
    return SDL_SCANCODE_AC_HOME;
  case DOM_PK_NUMPAD_DIVIDE:
    return SDL_SCANCODE_KP_DIVIDE;
  case DOM_PK_ALT_RIGHT:
    return SDL_SCANCODE_RALT;
  case DOM_PK_HELP:
    return SDL_SCANCODE_HELP;
  case DOM_PK_NUM_LOCK:
    return SDL_SCANCODE_NUMLOCKCLEAR;
  case DOM_PK_HOME:
    return SDL_SCANCODE_HOME;
  case DOM_PK_ARROW_UP:
    return SDL_SCANCODE_UP;
  case DOM_PK_PAGE_UP:
    return SDL_SCANCODE_PAGEUP;
  case DOM_PK_ARROW_LEFT:
    return SDL_SCANCODE_LEFT;
  case DOM_PK_ARROW_RIGHT:
    return SDL_SCANCODE_RIGHT;
  case DOM_PK_END:
    return SDL_SCANCODE_END;
  case DOM_PK_ARROW_DOWN:
    return SDL_SCANCODE_DOWN;
  case DOM_PK_PAGE_DOWN:
    return SDL_SCANCODE_PAGEDOWN;
  case DOM_PK_INSERT:
    return SDL_SCANCODE_INSERT;
  case DOM_PK_DELETE:
    return SDL_SCANCODE_DELETE;
  case DOM_PK_META_LEFT:
    return SDL_SCANCODE_LGUI;
  case DOM_PK_META_RIGHT:
    return SDL_SCANCODE_RGUI;
  case DOM_PK_CONTEXT_MENU:
    return SDL_SCANCODE_APPLICATION;
  case DOM_PK_POWER:
    return SDL_SCANCODE_POWER;
  case DOM_PK_BROWSER_SEARCH:
    return SDL_SCANCODE_AC_SEARCH;
  case DOM_PK_BROWSER_FAVORITES:
    return SDL_SCANCODE_AC_BOOKMARKS;
  case DOM_PK_BROWSER_REFRESH:
    return SDL_SCANCODE_AC_REFRESH;
  case DOM_PK_BROWSER_STOP:
    return SDL_SCANCODE_AC_STOP;
  case DOM_PK_BROWSER_FORWARD:
    return SDL_SCANCODE_AC_FORWARD;
  case DOM_PK_BROWSER_BACK:
    return SDL_SCANCODE_AC_BACK;
  case DOM_PK_MEDIA_SELECT:
    return SDL_SCANCODE_MEDIASELECT;
  }

  return SDL_SCANCODE_UNKNOWN;
}
EM_JS(void, main_thread_display_update,
      (QemuConsole * con, int x, int y, int w, int h, void *pixelData), {
        let cv = Module['canvasRoot'][con];
        // console.log(pixelData);
        let ctx = cv.getContext("2d");
        let da = w * h * 4;
        // console.log(HEAPU8);
        let ua = HEAPU8.subarray(pixelData, pixelData + da);
        for (let i = 3; i < ua.length; i += 4) {
          ua[i] = 255;
        }
        // console.log(ua);
        // console.log(ua);
        let id = new ImageData(new Uint8ClampedArray(ua), w, h);

        ctx.putImageData(id, x, y);
        // console.log(id);
      });
static void wasm_g(void *sd) {
  struct MainThreadUpdateRequest *updReq = (struct MainThreadUpdateRequest *)sd;
  main_thread_display_update(updReq->wasmConsole->dcl.con, updReq->x, updReq->y,
                             updReq->w, updReq->h, updReq->pixelData);
}
static void wasm_gfx_update(struct DisplayChangeListener *dcl, int x, int y,
                            int w, int h) {
  char xyzwh[255];
  WasmConsole *console = container_of(dcl, WasmConsole, dcl);
  //   QemuConsole* con = console->dcl.con;

  sprintf(xyzwh, "X: %d, Y: %d, W: %d, H: %d\n", x, y, w, h);
  //   printf("BPP %d\n", surface_bytes_per_pixel(console->surface));

  int format = 0;

  switch (surface_format(console->surface)) {
  case PIXMAN_x1r5g5b5:
    format = SDL_PIXELFORMAT_ARGB1555;
    break;
  case PIXMAN_r5g6b5:
    format = SDL_PIXELFORMAT_RGB565;
    break;
  case PIXMAN_a8r8g8b8:
  case PIXMAN_x8r8g8b8:
    format = SDL_PIXELFORMAT_ARGB8888;
    break;
  case PIXMAN_a8b8g8r8:
  case PIXMAN_x8b8g8r8:
    format = SDL_PIXELFORMAT_ABGR8888;
    break;
  case PIXMAN_r8g8b8a8:
  case PIXMAN_r8g8b8x8:
    format = SDL_PIXELFORMAT_RGBA8888;
    break;
  case PIXMAN_b8g8r8x8:
    format = SDL_PIXELFORMAT_BGRX8888;
    break;
  case PIXMAN_b8g8r8a8:
    format = SDL_PIXELFORMAT_BGRA8888;
    break;
  default:
    printf("Not allowed to use a format that is not handleable. \n");
    exit(-1);
  }

  struct MainThreadUpdateRequest *request =
      g_new0(struct MainThreadUpdateRequest, 1);

  //   if (format == SDL_PIXELFORMAT_RGBA8888) {
  //     request->h = h;
  //     request->w = w;
  //     request->x = x;
  //     request->y = y;
  //     request->pixelData = surface_data(console->surface) + y *
  //     surface_stride(console->surface) + x *
  //     surface_bytes_per_pixel(console->surface); request->wasmConsole =
  //     console;
  // em_proxying_queue* q =
  //     emscripten_proxy_get_system_queue();
  //     emscripten_proxy_sync(q, emscripten_main_runtime_thread_id(), wasm_g,
  //     request); return;
  //   }
  SDL_Rect rect;
  rect.x = x;
  rect.y = y;
  rect.h = h;
  rect.w = w;
  SDL_Rect dstRect;
  rect.x = 0;
  rect.y = 0;
  rect.h = h;
  rect.w = w;
  uint8_t *dat = surface_data(console->surface);
int bpp = surface_bytes_per_pixel(console->surface);

uint8_t *dat2 = malloc(w * h * bpp);

for (int row = 0; row < h; row++) {
    memcpy(
        dat2 + row * w * bpp,                 // destination row
        dat + (y + row) * surface_stride(console->surface) + x * bpp, // source row + x offset
        w * bpp                               // copy only rectangle width
    );
}

  SDL_Surface *surface2 = SDL_CreateRGBSurfaceWithFormatFrom(dat2, w, h, surface_bits_per_pixel(console->surface), w * surface_bytes_per_pixel(console->surface), format);

  SDL_PixelFormat *fmt = SDL_AllocFormat(SDL_PIXELFORMAT_RGBA32);

  SDL_Surface *convertedSurface = SDL_ConvertSurface(surface2, fmt, 0);
  SDL_FreeFormat(fmt);
  request->h = h;
  request->w = w;
  request->x = x;
  request->y = y;
  request->pixelData = convertedSurface->pixels;
  request->wasmConsole = console;
  em_proxying_queue *q = emscripten_proxy_get_system_queue();
  emscripten_proxy_sync(q, emscripten_main_runtime_thread_id(), wasm_g,
                        request);

  SDL_FreeSurface(surface2);
  SDL_FreeSurface(convertedSurface);
  free(dat2);
}
static bool emkey_listener(int eventType,
                           const EmscriptenKeyboardEvent *keyEvent,
                           void *userData) {
  int scanCode = (int)Emscripten_MapScanCode(keyEvent->code);
  WasmConsole *cons = (WasmConsole *)userData;
  if (scanCode >= qemu_input_map_usb_to_qcode_len) {
    return false;
  }
  int qcode = qemu_input_map_usb_to_qcode[scanCode];
  if (eventType == EMSCRIPTEN_EVENT_KEYDOWN) {
    qkbd_state_key_event(cons->kbdState, qcode, true);

  } else {
    qkbd_state_key_event(cons->kbdState, qcode, false);
  }
  return true;
};

EM_JS(void, main_thread_display_change,
      (QemuConsole * con, int w, int h, void *surfacePtr, int fmt, int fmtSize,
       const char *uuid, size_t uuid_len),
      {
        const str = UTF8ToString(uuid, uuid_len);
        console.log(str);
        console.log(HEAPU8.subarray(surfacePtr, surfacePtr + w * h * 4));
        console.log(fmt, fmtSize, w, h);
        let cr = Module['canvasRoot'][con];
        if (!cr) {
          cr = Module['canvasRoot'][con] = document.createElement('canvas');
        }
        let canvasCreationFunction = Module['onCanvasCreated'];
        if (!canvasCreationFunction) {
          canvasCreationFunction = (element) => {
            document.body.appendChild(element);
          };
        }
        canvasCreationFunction(cr);
        cr.width = w;
        cr.height = h;
        let ctx = cr.getContext('2d');
        ctx.fillStyle = 'black';
        cr.id = "q-" + con.toString(10);
        cr.tabIndex = 0;
        // Fill entire canvas
        ctx.fillRect(0, 0, cr.width, cr.height);
        console.log(cr);
      });

static void wasm_gfx_switch_tramp(void *data) {
  struct MainThreadSwitchTrampolineData *trampoline_data =
      (struct MainThreadSwitchTrampolineData *)data;
  char *rand = g_uuid_string_random();
  GString *selector = g_string_new(NULL);
  g_string_printf(selector, "#q-%d", (int)(trampoline_data->dcl->con));
  size_t strLen = strlen(rand);
  main_thread_display_change(
      trampoline_data->dcl->con, trampoline_data->surface->image->width,
      trampoline_data->surface->image->height,
      trampoline_data->surface->image->data,
      trampoline_data->surface->image->format,
      surface_bytes_per_pixel(trampoline_data->surface), rand, strLen);
  if (!trampoline_data->console->evtListenerSet) {
    emscripten_set_keydown_callback(selector->str, trampoline_data->console,
                                    false, emkey_listener);
    emscripten_set_keyup_callback(selector->str, trampoline_data->console,
                                  false, emkey_listener);
    trampoline_data->console->evtListenerSet = true;
  }
  g_free(selector);
}
static void wasm_gfx_switch(struct DisplayChangeListener *dcl,
                            struct DisplaySurface *disp) {
  em_proxying_queue *pq = emscripten_proxy_get_system_queue();
  WasmConsole *console = container_of(dcl, WasmConsole, dcl);
  console->surface = disp;
  struct MainThreadSwitchTrampolineData *dat =
      g_new0(struct MainThreadSwitchTrampolineData, 1);
  dat->dcl = dcl;
  dat->surface = disp;
  dat->console = console;
  disp->image->data[0] = 1;
  emscripten_proxy_sync(pq, emscripten_main_runtime_thread_id(),
                        wasm_gfx_switch_tramp, dat);

  graphic_hw_update(dcl->con);
  g_free(dat);
}
static bool wasm_gfx_check_fmt(struct DisplayChangeListener *dcl,
                               pixman_format_code_t format) {

  return (format == PIXMAN_x8r8g8b8 || format == PIXMAN_a8r8g8b8 ||
          format == PIXMAN_a8b8g8r8 || format == PIXMAN_x8b8g8r8 ||
          format == PIXMAN_b8g8r8x8 || format == PIXMAN_b8g8r8a8 ||
          format == PIXMAN_r8g8b8x8 || format == PIXMAN_r8g8b8a8 ||
          format == PIXMAN_x1r5g5b5 || format == PIXMAN_r5g6b5);
}
static void wasm_gfx_refresh(struct DisplayChangeListener *dcl) {

  graphic_hw_update(dcl->con);
}
//     /* optional */
//     void (*dpy_gfx_switch)(DisplayChangeListener *dcl,
//                            struct DisplaySurface *new_surface);
//     /* optional */
//     bool (*dpy_gfx_check_format)(DisplayChangeListener *dcl,
//                                  pixman_format_code_t format);

static const DisplayChangeListenerOps dcl_wasm_2d = {
    .dpy_name = "wasm-listener",
    .dpy_gfx_update = wasm_gfx_update,
    .dpy_gfx_switch = wasm_gfx_switch,
    .dpy_gfx_check_format = wasm_gfx_check_fmt,
    .dpy_refresh = wasm_gfx_refresh
    // .dpy_mouse_set = sdl_mouse_warp,
    // .dpy_cursor_define = sdl_mouse_define,
};

#ifndef __EMSCRIPTEN__

static void wasm_dpy_init(DisplayState *ds, DisplayOptions *opts) {
    ququ = g_queue_new()
        printf("You can't use the WASM display unless you are building for
        wasm32-unknown-unknown"); exit(1); //

}
#else

// js console struct: {console_ptr: number}
EM_ASYNC_JS(void, main_thread_js, (void *dsState), {
  console.log(HEAPU8);
  self.consoles = [];
  Module["canvasRoot"] = {};
});
static void onMainThread(void *arg) { main_thread_js(arg); }
static void wasm_dpy_init(DisplayState *ds, DisplayOptions *opts) {
  emscripten_console_log("Initializing WASM display\n");
  em_proxying_queue *pq = emscripten_proxy_get_system_queue();
  ququ = g_queue_new();
  int i;
  for (i = 0;; i++) {
    QemuConsole *con = qemu_console_lookup_by_index(i);
    if (!con) {
      break;
    };

    WasmConsole *dcl = g_new0(WasmConsole, 1);
    dcl->dcl.ops = &dcl_wasm_2d;
    dcl->dcl.con = con;
    dcl->kbdState = qkbd_state_init(con);
    dcl->randStr = NULL;
    dcl->len = 0;
    dcl->evtListenerSet = false;
    emscripten_proxy_sync(pq, emscripten_main_runtime_thread_id(), onMainThread,
                          &dcl->dcl);
    register_displaychangelistener(&dcl->dcl);
  }
}
#endif
static QemuDisplay wasm_display = {
    .early_init = NULL,
    .init = wasm_dpy_init,
    .type = DISPLAY_TYPE_WASM, // replace wiht QEMU_DISPLAY_WASM,
    .vc = NULL};

static void register_wasm(void) { qemu_display_register(&wasm_display); }
type_init(register_wasm);
