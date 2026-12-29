// clang-noasm: BLOOD_CC wrapper for Blood on Windows ARM64.
//
// Blood appends -fno-gnu-inline-asm to every fetched package's C compile
// (compiler/emit/native/compile.blood). On Windows ARM64, <windows.h> includes
// Clang's <intrin.h>, whose __nop() uses __asm__ under __aarch64__, so pkg/ui's
// C host fails with "GNU-style inline assembly is disabled". This wrapper
// replaces the flag with -fgnu-inline-asm and forwards everything else to
// clang.exe (from BLOOD_REAL_CC, PATH, or the default LLVM install).
//
// Remove once anomalyco/blood#214 is fixed upstream.

#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int append_arg(wchar_t *dst, const wchar_t *arg) {
    const wchar_t *p = arg;
    int quote = (*p == L'\0' || wcspbrk(p, L" \t\n\v\"") != NULL);
    wchar_t *out = dst;
    if (quote) *out++ = L'"';
    for (;; p++) {
        size_t backslashes = 0;
        while (*p == L'\\') {
            p++;
            backslashes++;
        }
        if (*p == L'\0') {
            size_t count = quote ? backslashes * 2 : backslashes;
            while (count > 0) {
                *out++ = L'\\';
                count--;
            }
            break;
        }
        if (*p == L'"') {
            size_t count = backslashes * 2 + 1;
            while (count > 0) {
                *out++ = L'\\';
                count--;
            }
            *out++ = L'"';
        } else {
            while (backslashes > 0) {
                *out++ = L'\\';
                backslashes--;
            }
            *out++ = *p;
        }
    }
    if (quote) *out++ = L'"';
    return (int)(out - dst);
}

static int find_clang(wchar_t *out, DWORD cap) {
    const wchar_t *override = _wgetenv(L"BLOOD_REAL_CC");
    if (override && override[0]) {
        wcsncpy(out, override, cap - 1);
        out[cap - 1] = L'\0';
        return 1;
    }
    DWORD n = SearchPathW(NULL, L"clang.exe", NULL, cap, out, NULL);
    if (n > 0 && n < cap) return 1;
    const wchar_t *roots[3] = {
        _wgetenv(L"ProgramFiles"),
        _wgetenv(L"ProgramFiles(x86)"),
        _wgetenv(L"LLVM_HOME"),
    };
    for (int i = 0; i < 3; i++) {
        if (!roots[i] || !roots[i][0]) continue;
        if (i == 2) {
            swprintf(out, cap, L"%ls\\bin\\clang.exe", roots[i]);
        } else {
            swprintf(out, cap, L"%ls\\LLVM\\bin\\clang.exe", roots[i]);
        }
        if (GetFileAttributesW(out) != INVALID_FILE_ATTRIBUTES) return 1;
    }
    return 0;
}

int wmain(int argc, wchar_t **argv) {
    wchar_t clang[1024];
    if (!find_clang(clang, 1024)) {
        fwprintf(stderr, L"clang-noasm: cannot find clang.exe; set BLOOD_REAL_CC\n");
        return 127;
    }
    size_t cap = wcslen(clang) * 2 + 8;
    for (int i = 1; i < argc; i++) cap += wcslen(argv[i]) * 2 + 8;
    wchar_t *cmd = (wchar_t *)malloc(cap * sizeof(wchar_t));
    if (!cmd) return 127;
    wchar_t *p = cmd;
    p += append_arg(p, clang);
    for (int i = 1; i < argc; i++) {
        *p++ = L' ';
        if (wcscmp(argv[i], L"-fno-gnu-inline-asm") == 0) {
            p += append_arg(p, L"-fgnu-inline-asm");
        } else {
            p += append_arg(p, argv[i]);
        }
    }
    *p = L'\0';

    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    HANDLE stdin_h = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE stdout_h = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE stderr_h = GetStdHandle(STD_ERROR_HANDLE);
    if (stdin_h != NULL && stdin_h != INVALID_HANDLE_VALUE
        && stdout_h != NULL && stdout_h != INVALID_HANDLE_VALUE
        && stderr_h != NULL && stderr_h != INVALID_HANDLE_VALUE) {
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = stdin_h;
        si.hStdOutput = stdout_h;
        si.hStdError = stderr_h;
    }
    if (!CreateProcessW(NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
        fwprintf(stderr, L"clang-noasm: cannot start %ls (error %lu)\n", clang, GetLastError());
        free(cmd);
        return 127;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 127;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    free(cmd);
    return (int)code;
}
