#include "ime_internal.h"
#include "hangul.h"

#include <cstring>
#include <strsafe.h>

#ifndef VK_HANGUL
#define VK_HANGUL 0x15
#endif

namespace {
const DWORD kPrivateSignature = 0x4F4B5A4D; // "MZKO"
const size_t kMaxKeys = 256;
const DWORD kCompositionFlags =
    GCS_COMPSTR | GCS_COMPATTR | GCS_COMPCLAUSE | GCS_CURSORPOS;

struct ImePrivate {
    DWORD signature;
    DWORD keyCount;
    WCHAR keys[kMaxKeys];
};

ImePrivate* LockPrivate(HIMC himc)
{
    MzInputContext* context = ImmLockIMC(himc);
    if (!context)
        return NULL;

    bool valid = true;
    if (!context->hPrivate) {
        context->hPrivate = ImmCreateIMCC(sizeof(ImePrivate));
        valid = context->hPrivate != NULL;
    } else if (ImmGetIMCCSize(context->hPrivate) < sizeof(ImePrivate)) {
        HIMCC resized = ImmReSizeIMCC(context->hPrivate, sizeof(ImePrivate));
        if (resized) {
            context->hPrivate = resized;
        } else {
            valid = false;
        }
    }
    const HIMCC privateHandle = context->hPrivate;
    ImmUnlockIMC(himc);
    if (!valid || !privateHandle)
        return NULL;

    ImePrivate* data = static_cast<ImePrivate*>(ImmLockIMCC(privateHandle));
    if (!data)
        return NULL;
    if (data->signature != kPrivateSignature) {
        std::memset(data, 0, sizeof(*data));
        data->signature = kPrivateSignature;
    }
    if (data->keyCount > kMaxKeys)
        data->keyCount = 0;
    return data;
}

void UnlockPrivate(HIMC himc)
{
    MzInputContext* context = ImmLockIMC(himc);
    if (!context)
        return;
    if (context->hPrivate)
        ImmUnlockIMCC(context->hPrivate);
    ImmUnlockIMC(himc);
}

bool HasKeys(HIMC himc)
{
    ImePrivate* data = LockPrivate(himc);
    if (!data)
        return false;
    const bool hasKeys = data->keyCount != 0;
    UnlockPrivate(himc);
    return hasKeys;
}

HangulComposer MakeComposer(const ImePrivate& data)
{
    HangulComposer composer;
    for (DWORD i = 0; i < data.keyCount; ++i)
        composer.Feed(data.keys[i]);
    return composer;
}

bool StoreComposition(HIMC himc, const std::wstring& text, bool result)
{
    MzInputContext* context = ImmLockIMC(himc);
    if (!context)
        return false;

    const DWORD chars = static_cast<DWORD>(text.size());
    const DWORD textBytes = chars * sizeof(WCHAR);
    const DWORD clauseBytes = chars ? 2 * sizeof(DWORD) : 0;
    const DWORD attrBytes = result ? 0 : chars;
    const DWORD totalBytes = sizeof(MzCompositionString) + textBytes +
        attrBytes + clauseBytes;
    if (!context->hCompStr) {
        context->hCompStr = ImmCreateIMCC(totalBytes);
    } else {
        HIMCC resized = ImmReSizeIMCC(context->hCompStr, totalBytes);
        if (resized)
            context->hCompStr = resized;
        else {
            ImmUnlockIMC(himc);
            return false;
        }
    }
    HIMCC handle = context->hCompStr;
    ImmUnlockIMC(himc);
    if (!handle)
        return false;

    MzCompositionString* comp = static_cast<MzCompositionString*>(ImmLockIMCC(handle));
    if (!comp)
        return false;
    std::memset(comp, 0, totalBytes);
    comp->dwSize = totalBytes;
    DWORD offset = sizeof(MzCompositionString);
    if (result) {
        if (chars) {
            comp->dwResultStrLen = chars;
            comp->dwResultStrOffset = offset;
            std::memcpy(reinterpret_cast<BYTE*>(comp) + offset,
                        text.data(), textBytes);
            offset += textBytes;
            comp->dwResultClauseLen = 2 * sizeof(DWORD);
            comp->dwResultClauseOffset = offset;
            DWORD* clauses = reinterpret_cast<DWORD*>(
                reinterpret_cast<BYTE*>(comp) + offset);
            clauses[0] = 0;
            clauses[1] = chars;
        }
    } else if (chars) {
        comp->dwCompStrLen = chars;
        comp->dwCompStrOffset = offset;
        std::memcpy(reinterpret_cast<BYTE*>(comp) + offset,
                    text.data(), textBytes);
        offset += textBytes;
        comp->dwCompAttrLen = chars;
        comp->dwCompAttrOffset = offset;
        std::memset(reinterpret_cast<BYTE*>(comp) + offset, ATTR_INPUT, chars);
        offset += chars;
        comp->dwCompClauseLen = 2 * sizeof(DWORD);
        comp->dwCompClauseOffset = offset;
        DWORD* clauses = reinterpret_cast<DWORD*>(
            reinterpret_cast<BYTE*>(comp) + offset);
        clauses[0] = 0;
        clauses[1] = chars;
        comp->dwCursorPos = chars;
    }
    return ImmUnlockIMCC(handle) != FALSE;
}

void ClearKeys(ImePrivate* data)
{
    data->keyCount = 0;
}

bool AddMessage(MzTransMsgList* list, UINT capacity, UINT& count,
                UINT message, WPARAM wParam = 0, LPARAM lParam = 0)
{
    if (count >= capacity)
        return false;
    MzTransMsg& msg = list->TransMsg[count++];
    msg.message = message;
    msg.wParam = wParam;
    msg.lParam = lParam;
    return true;
}

bool GenerateMessage(HIMC himc, UINT message, WPARAM wParam = 0,
                     LPARAM lParam = 0)
{
    MzInputContext* context = ImmLockIMC(himc);
    if (!context)
        return false;
    const DWORD oldCount = context->dwNumMsgBuf;
    const DWORD newSize = (oldCount + 1) * sizeof(MzTransMsg);
    HIMCC handle = context->hMsgBuf
        ? ImmReSizeIMCC(context->hMsgBuf, newSize)
        : ImmCreateIMCC(newSize);
    if (!handle) {
        ImmUnlockIMC(himc);
        return false;
    }
    context->hMsgBuf = handle;
    MzTransMsg* messages = static_cast<MzTransMsg*>(ImmLockIMCC(handle));
    if (!messages) {
        ImmUnlockIMC(himc);
        return false;
    }
    messages[oldCount].message = message;
    messages[oldCount].wParam = wParam;
    messages[oldCount].lParam = lParam;
    ImmUnlockIMCC(handle);
    context->dwNumMsgBuf = oldCount + 1;
    ImmUnlockIMC(himc);
    return ImmGenerateMessage(himc) != FALSE;
}

bool IsModifierPressed(const BYTE* state, BYTE key)
{
    return state && (state[key] & 0x80) != 0;
}

bool IsPrintableSeparator(UINT key)
{
    return (key >= '0' && key <= '9') ||
           (key >= VK_OEM_1 && key <= VK_OEM_3) ||
           (key >= VK_OEM_4 && key <= VK_OEM_8) ||
           key == VK_OEM_102;
}

bool CanProcess(HIMC himc, UINT key, const BYTE* state)
{
    if (key == VK_HANGUL)
        return true;
    if (IsModifierPressed(state, VK_CONTROL) ||
        IsModifierPressed(state, VK_MENU))
        return false;
    if (key >= 'A' && key <= 'Z') {
        MzInputContext* context = ImmLockIMC(himc);
        if (!context)
            return false;
        const bool open = context->fOpen &&
            (context->fdwConversion & IME_CMODE_NATIVE);
        ImmUnlockIMC(himc);
        return open;
    }
    if (HasKeys(himc)) {
        return key == VK_BACK || key == VK_ESCAPE ||
               key == VK_RETURN || key == VK_SPACE ||
               IsPrintableSeparator(key);
    }
    return false;
}

void FinishComposition(HIMC himc, ImePrivate* data, MzTransMsgList* list,
                       UINT capacity, UINT& count, const std::wstring& text)
{
    if (!text.empty()) {
        StoreComposition(himc, text, true);
        AddMessage(list, capacity, count, WM_IME_COMPOSITION, 0,
                   GCS_RESULTSTR | GCS_RESULTCLAUSE);
    }
    ClearKeys(data);
    AddMessage(list, capacity, count, WM_IME_ENDCOMPOSITION);
}
}

extern "C" {

BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID)
{
    return TRUE;
}

BOOL WINAPI ImeInquire(MzImeInfo* info, WCHAR* className, DWORD)
{
    if (!info || !className)
        return FALSE;
    info->dwPrivateDataSize = sizeof(ImePrivate);
    info->fdwProperty = IME_PROP_UNICODE | IME_PROP_AT_CARET;
    info->fdwConversionCaps = IME_CMODE_NATIVE | IME_CMODE_FULLSHAPE;
    info->fdwSentenceCaps = 0;
    info->fdwUICaps = 0;
    info->fdwSCSCaps = 0;
    info->fdwSelectCaps = SELECT_CAP_CONVERSION;
    return SUCCEEDED(StringCchCopyW(className, 64, L"MZIMEKO"));
}

DWORD WINAPI ImeConversionList(HIMC, LPCWSTR, LPVOID, DWORD, UINT)
{
    return 0;
}

BOOL WINAPI ImeDestroy(UINT)
{
    return TRUE;
}

LRESULT WINAPI ImeEscape(HIMC, UINT, LPVOID)
{
    return FALSE;
}

BOOL WINAPI ImeSelect(HIMC, BOOL)
{
    return TRUE;
}

BOOL WINAPI ImeSetActiveContext(HIMC, BOOL)
{
    return TRUE;
}

BOOL WINAPI ImeProcessKey(HIMC himc, UINT key, LPARAM keyData,
                          const BYTE* keyState)
{
    if (!himc || (keyData & 0x80000000))
        return FALSE;
    return CanProcess(himc, key, keyState) ? TRUE : FALSE;
}

UINT WINAPI ImeToAsciiEx(UINT key, UINT scanCode, const BYTE* keyState,
                         MzTransMsgList* list, UINT, HIMC himc)
{
    if (!list)
        return 0;
    if (!himc || (scanCode & 0x8000)) {
        list->uMsgCount = 0;
        return 0;
    }
    const UINT capacity = list->uMsgCount;
    UINT count = 0;
    ImePrivate* data = LockPrivate(himc);
    if (!data) {
        list->uMsgCount = 0;
        return 0;
    }

    if (key == VK_HANGUL) {
        if (data->keyCount) {
            HangulComposer pending = MakeComposer(*data);
            FinishComposition(himc, data, list, capacity, count,
                              pending.Text());
        }
        UnlockPrivate(himc);
        MzInputContext* context = ImmLockIMC(himc);
        if (context) {
            const BOOL open = !context->fOpen;
            if (open)
                context->fdwConversion |= IME_CMODE_NATIVE;
            ImmUnlockIMC(himc);
            ImmSetOpenStatus(himc, open);
        }
        list->uMsgCount = count;
        return count;
    }

    HangulComposer composer = MakeComposer(*data);
    if (key >= 'A' && key <= 'Z') {
        const wchar_t letter = IsModifierPressed(keyState, VK_SHIFT)
            ? static_cast<wchar_t>(key)
            : static_cast<wchar_t>(key + ('a' - 'A'));
        if (data->keyCount == kMaxKeys) {
            UnlockPrivate(himc);
            list->uMsgCount = 0;
            return 0;
        }
        if (composer.Feed(letter)) {
            if (data->keyCount == 0)
                AddMessage(list, capacity, count, WM_IME_STARTCOMPOSITION);
            data->keys[data->keyCount++] = letter;
            composer = MakeComposer(*data);
            if (StoreComposition(himc, composer.Text(), false))
                AddMessage(list, capacity, count, WM_IME_COMPOSITION, 0,
                           kCompositionFlags);
        }
    } else if (key == VK_BACK && data->keyCount) {
        --data->keyCount;
        composer = MakeComposer(*data);
        StoreComposition(himc, composer.Text(), false);
        if (data->keyCount) {
            AddMessage(list, capacity, count, WM_IME_COMPOSITION, 0,
                       kCompositionFlags);
        } else {
            AddMessage(list, capacity, count, WM_IME_COMPOSITION, 0,
                       kCompositionFlags);
            AddMessage(list, capacity, count, WM_IME_ENDCOMPOSITION);
        }
    } else if (key == VK_ESCAPE && data->keyCount) {
        ClearKeys(data);
        StoreComposition(himc, L"", false);
        AddMessage(list, capacity, count, WM_IME_COMPOSITION, 0,
                   kCompositionFlags);
        AddMessage(list, capacity, count, WM_IME_ENDCOMPOSITION);
    } else if ((key == VK_RETURN || key == VK_SPACE) && data->keyCount) {
        std::wstring result = composer.Text();
        if (key == VK_SPACE)
            result.push_back(L' ');
        FinishComposition(himc, data, list, capacity, count, result);
    } else if (IsPrintableSeparator(key) && data->keyCount) {
        FinishComposition(himc, data, list, capacity, count, composer.Text());
        WCHAR translated[8] = {0};
        BYTE emptyKeyState[256] = {0};
        const int translatedCount = ToUnicode(
            key, scanCode, keyState ? keyState : emptyKeyState, translated,
            static_cast<int>(sizeof(translated) / sizeof(translated[0])), 0);
        if (translatedCount > 0) {
            AddMessage(list, capacity, count, WM_IME_CHAR,
                       static_cast<WPARAM>(translated[0]), 1);
        }
    }

    UnlockPrivate(himc);
    list->uMsgCount = count;
    return count;
}

BOOL WINAPI NotifyIME(HIMC himc, DWORD action, DWORD index, DWORD value)
{
    if (!himc)
        return FALSE;

    if (action == NI_CONTEXTUPDATED && value == IMC_SETOPENSTATUS) {
        MzInputContext* context = ImmLockIMC(himc);
        if (!context)
            return FALSE;
        const bool open = context->fOpen != FALSE;
        ImmUnlockIMC(himc);
        if (open || !HasKeys(himc))
            return TRUE;
        index = CPS_COMPLETE;
        action = NI_COMPOSITIONSTR;
    }

    if (action == NI_COMPOSITIONSTR &&
        (index == CPS_CANCEL || index == CPS_COMPLETE)) {
        ImePrivate* data = LockPrivate(himc);
        if (!data)
            return FALSE;
        const bool hasKeys = data->keyCount != 0;
        const bool commit = index == CPS_COMPLETE;
        if (!hasKeys) {
            UnlockPrivate(himc);
            return TRUE;
        }
        if (commit && hasKeys) {
            HangulComposer composer = MakeComposer(*data);
            if (!StoreComposition(himc, composer.Text(), true)) {
                UnlockPrivate(himc);
                return FALSE;
            }
        } else {
            if (!StoreComposition(himc, L"", false)) {
                UnlockPrivate(himc);
                return FALSE;
            }
        }
        ClearKeys(data);
        UnlockPrivate(himc);
        const LPARAM composition = commit
            ? GCS_RESULTSTR | GCS_RESULTCLAUSE : kCompositionFlags;
        if (!GenerateMessage(himc, WM_IME_COMPOSITION, 0, composition))
            return FALSE;
        return GenerateMessage(himc, WM_IME_ENDCOMPOSITION);
    }
    return action == NI_CONTEXTUPDATED;
}

BOOL WINAPI ImeSetCompositionString(HIMC, DWORD, LPVOID, DWORD, LPVOID, DWORD)
{
    return FALSE;
}

BOOL WINAPI ImeConfigure(HKL, HWND, DWORD, LPVOID)
{
    return FALSE;
}

BOOL WINAPI ImeRegisterWord(HKL, LPCWSTR, DWORD, LPCWSTR)
{
    return FALSE;
}

BOOL WINAPI ImeUnregisterWord(HKL, LPCWSTR, DWORD, LPCWSTR)
{
    return FALSE;
}

UINT WINAPI ImeGetRegisterWordStyle(HKL, UINT, LPVOID)
{
    return 0;
}

UINT WINAPI ImeEnumRegisterWord(HKL, LPVOID, LPCWSTR,
                                DWORD, LPCWSTR, LPVOID)
{
    return 0;
}

}
