// Receives WM_DROPFILES for the app's window and keeps the paths until the app asks for them.
// Everything here runs on the window's own thread: attach and take are called from the app's
// loop, and Windows calls the window procedure on that same thread.

#include <stddef.h>
#include <stdint.h>

uint64_t sitecrafter_drop_attach(void);
uint64_t sitecrafter_drop_take(uint8_t *out, size_t cap);

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>
#include <stdlib.h>
#include <string.h>

#define DROP_MAX_FILES 200u
#define DROP_MAX_BYTES (1024u * 1024u)

static HWND g_window;
static WNDPROC g_previous;
// UTF-8 paths, each followed by a line feed, which no Windows path can contain.
static char *g_paths;
static size_t g_length;

static void drop_keep(HDROP drop) {
    UINT count = DragQueryFileW(drop, 0xFFFFFFFFu, NULL, 0);
    if (count > DROP_MAX_FILES) count = DROP_MAX_FILES;
    for (UINT i = 0; i < count; i++) {
        UINT units = DragQueryFileW(drop, i, NULL, 0);
        if (units == 0 || units > 32767u) continue;
        wchar_t *wide = (wchar_t *)malloc(((size_t)units + 1u) * sizeof(wchar_t));
        if (!wide) return;
        if (DragQueryFileW(drop, i, wide, units + 1u) == units) {
            // A name that is not valid Unicode cannot be opened by the app, so it is left out.
            int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide, (int)units, NULL, 0, NULL, NULL);
            if (bytes > 0 && g_length + (size_t)bytes + 1u <= DROP_MAX_BYTES) {
                char *grown = (char *)realloc(g_paths, g_length + (size_t)bytes + 1u);
                if (grown) {
                    g_paths = grown;
                    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide, (int)units, g_paths + g_length, bytes, NULL, NULL);
                    g_length += (size_t)bytes;
                    g_paths[g_length++] = '\n';
                }
            }
        }
        free(wide);
    }
}

static LRESULT CALLBACK drop_proc(HWND window, UINT message, WPARAM wp, LPARAM lp) {
    WNDPROC previous = g_previous;
    if (message == WM_DROPFILES) {
        drop_keep((HDROP)wp);
        DragFinish((HDROP)wp);
        SetForegroundWindow(window);
        return 0;
    }
    if (message == WM_NCDESTROY) {
        SetWindowLongPtrW(window, GWLP_WNDPROC, (LONG_PTR)previous);
        g_window = NULL;
        g_previous = NULL;
    }
    return CallWindowProcW(previous, window, message, wp, lp);
}

static BOOL CALLBACK drop_find(HWND window, LPARAM found) {
    LONG_PTR style = GetWindowLongPtrW(window, GWL_STYLE);
    if (IsWindowVisible(window) && GetWindow(window, GW_OWNER) == NULL && (style & WS_THICKFRAME) != 0) {
        *(HWND *)found = window;
        return FALSE;
    }
    return TRUE;
}

// 1 once the thread's main window accepts files. Cheap to call again.
uint64_t sitecrafter_drop_attach(void) {
    if (g_window) return 1;
    HWND window = NULL;
    EnumThreadWindows(GetCurrentThreadId(), drop_find, (LPARAM)&window);
    if (!window) return 0;
    WNDPROC previous = (WNDPROC)GetWindowLongPtrW(window, GWLP_WNDPROC);
    if (!previous) return 0;
    g_previous = previous;
    if (!SetWindowLongPtrW(window, GWLP_WNDPROC, (LONG_PTR)drop_proc)) {
        g_previous = NULL;
        return 0;
    }
    g_window = window;
    DragAcceptFiles(window, TRUE);
    return 1;
}

// The number of bytes waiting. They are copied and forgotten only when all of them fit.
uint64_t sitecrafter_drop_take(uint8_t *out, size_t cap) {
    size_t length = g_length;
    if (length == 0 || cap < length) return (uint64_t)length;
    memcpy(out, g_paths, length);
    free(g_paths);
    g_paths = NULL;
    g_length = 0;
    return (uint64_t)length;
}

#else

uint64_t sitecrafter_drop_attach(void) { return 0; }

uint64_t sitecrafter_drop_take(uint8_t *out, size_t cap) {
    (void)out;
    (void)cap;
    return 0;
}

#endif
