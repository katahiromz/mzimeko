#include <windows.h>
#include <imm.h>

#include "../src/ime_internal.h"
#include "../src/immdev.h"
#include "../src/ime_keys.h"

#include <cstdio>

int wmain(int argc, wchar_t** argv)
{
    if (argc != 2)
        return 1;

    BYTE state[256] = {0};
    const LANGID english = MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US);
    const LANGID japanese = MAKELANGID(LANG_JAPANESE, SUBLANG_DEFAULT);
    if (!IsJapaneseHalfFullKey(VK_OEM_3, 0x29, 7, english, state) ||
        !IsJapaneseHalfFullKey(VK_OEM_3, 0x29, 4, japanese, state) ||
        IsJapaneseHalfFullKey(VK_OEM_3, 0x29, 4, english, state) ||
        IsJapaneseHalfFullKey(VK_OEM_3, 0x129, 7, japanese, state) ||
        IsJapaneseHalfFullKey(VK_HANJA, 0x29, 7, japanese, state) ||
        IsJapaneseHalfFullKey(VK_OEM_3, 0x28, 7, japanese, state))
        return 2;
    state[VK_SHIFT] = 0x80;
    if (IsJapaneseHalfFullKey(VK_OEM_3, 0x29, 4, japanese, state))
        return 3;
    state[VK_SHIFT] = 0;
    state[VK_CONTROL] = 0x80;
    if (IsJapaneseHalfFullKey(VK_OEM_3, 0x29, 4, japanese, state))
        return 4;
    state[VK_CONTROL] = 0;
    state[VK_MENU] = 0x80;
    if (IsJapaneseHalfFullKey(VK_OEM_3, 0x29, 4, japanese, state))
        return 5;

    HMODULE module = LoadLibraryW(argv[1]);
    if (!module) {
        std::fprintf(stderr, "Cannot load IME (error %lu)\n", GetLastError());
        return 6;
    }
    typedef BOOL (WINAPI *InquireFn)(LPIMEINFO, LPTSTR, DWORD);
    InquireFn inquire = reinterpret_cast<InquireFn>(
        GetProcAddress(module, "ImeInquire"));
    IMEINFO info = {0};
    WCHAR name[64] = {0};
    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    if (!inquire || !inquire(&info, name, 0) ||
        !inquire(&info, name, 0) ||
        !(info.fdwProperty & IME_PROP_UNICODE) ||
        (info.fdwProperty & IME_PROP_AT_CARET) ||
        !GetClassInfoExW(module, name, &wc) ||
        !(wc.style & CS_IME) || wc.cbWndExtra < 2 * sizeof(LONG_PTR) ||
        !wc.hIcon) {
        std::fprintf(stderr, "IME UI class or icon is missing\n");
        FreeLibrary(module);
        return 7;
    }
    UnregisterClassW(name, module);
    FreeLibrary(module);
    return 0;
}
