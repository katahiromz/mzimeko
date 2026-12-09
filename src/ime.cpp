#include "ime_internal.h"
#include "ime_resource.h"
#include "hangul.h"
#include "hanja.h"

#include <cstring>
#include <cwchar>
#include <strsafe.h>
#include <utility>
#include <vector>

extern "C" BOOL WINAPI ImeRegisterWord(HKL, LPCWSTR, DWORD, LPCWSTR);
extern "C" BOOL WINAPI ImeUnregisterWord(HKL, LPCWSTR, DWORD, LPCWSTR);

#ifndef VK_HANGUL
#define VK_HANGUL 0x15
#endif
#ifndef VK_HANJA
#define VK_HANJA 0x19
#endif

namespace {
const DWORD kPrivateSignature = 0x314B5A4D; // "MZK1"
const size_t kMaxKeys = 256;
const DWORD kCandidatePageSize = 10;
const WCHAR kUserDictionaryKey[] =
    L"Software\\Katayama Hirofumi MZ\\mzimeko\\Dictionary";
const size_t kMaxUserWordLength = 64;
const DWORD kMaxUserDictionaryEntries = 4096;
const DWORD kCompositionFlags =
    GCS_COMPSTR | GCS_COMPATTR | GCS_COMPCLAUSE | GCS_CURSORPOS;
HINSTANCE g_hInstance = NULL;

struct ImePrivate {
    DWORD signature;
    DWORD keyCount;
    WCHAR keys[kMaxKeys];
    DWORD candidateIndex;
    DWORD candidateCount;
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

bool IsHangulToggleKey(UINT key)
{
    return key == VK_HANGUL || key == VK_RMENU;
}

bool IsHanjaKey(UINT key)
{
    return key == VK_HANJA || key == VK_RCONTROL;
}

bool ReadUserDictionary(
    std::vector<std::pair<std::wstring, std::wstring> >& entries)
{
    HKEY root = NULL;
    LONG result = RegOpenKeyExW(HKEY_CURRENT_USER, kUserDictionaryKey, 0,
                                KEY_ENUMERATE_SUB_KEYS, &root);
    if (result == ERROR_FILE_NOT_FOUND)
        return true;
    if (result != ERROR_SUCCESS)
        return false;

    for (DWORD keyIndex = 0; ; ++keyIndex) {
        WCHAR reading[kMaxUserWordLength + 1] = {0};
        DWORD readingLength = kMaxUserWordLength + 1;
        result = RegEnumKeyExW(root, keyIndex, reading, &readingLength,
                               NULL, NULL, NULL, NULL);
        if (result == ERROR_NO_MORE_ITEMS)
            break;
        if (result != ERROR_SUCCESS) {
            RegCloseKey(root);
            return false;
        }

        HKEY readingKey = NULL;
        result = RegOpenKeyExW(root, reading, 0, KEY_QUERY_VALUE, &readingKey);
        if (result != ERROR_SUCCESS) {
            RegCloseKey(root);
            return false;
        }
        for (DWORD valueIndex = 0; ; ++valueIndex) {
            WCHAR registered[kMaxUserWordLength + 1] = {0};
            DWORD registeredLength = kMaxUserWordLength + 1;
            result = RegEnumValueW(readingKey, valueIndex, registered,
                                  &registeredLength, NULL, NULL, NULL, NULL);
            if (result == ERROR_NO_MORE_ITEMS)
                break;
            if (result != ERROR_SUCCESS) {
                RegCloseKey(readingKey);
                RegCloseKey(root);
                return false;
            }
            if (entries.size() == kMaxUserDictionaryEntries) {
                RegCloseKey(readingKey);
                RegCloseKey(root);
                return false;
            }
            entries.push_back(std::make_pair(
                std::wstring(reading, readingLength),
                std::wstring(registered, registeredLength)));
        }
        RegCloseKey(readingKey);
    }
    RegCloseKey(root);
    return true;
}

void PopulateDictionaryList(HWND dialog,
    const std::vector<std::pair<std::wstring, std::wstring> >& entries)
{
    HWND list = GetDlgItem(dialog, IDC_DICTIONARY_ENTRIES);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (std::vector<std::pair<std::wstring, std::wstring> >::const_iterator it =
             entries.begin();
         it != entries.end(); ++it) {
        std::wstring display = it->first + L"  ->  " + it->second;
        SendMessageW(list, LB_ADDSTRING, 0,
                     reinterpret_cast<LPARAM>(display.c_str()));
    }
}

void ShowDictionaryError(HWND dialog)
{
    MessageBoxW(dialog, L"The dictionary operation failed.",
                L"MZ-IMEKO Dictionary", MB_OK | MB_ICONERROR);
}

INT_PTR CALLBACK DictionaryEditorProc(HWND dialog, UINT message,
                                      WPARAM wParam, LPARAM lParam)
{
    std::vector<std::pair<std::wstring, std::wstring> >* entries =
        reinterpret_cast<std::vector<std::pair<std::wstring, std::wstring> >*>(
            GetWindowLongPtrW(dialog, DWLP_USER));
    if (message == WM_INITDIALOG) {
        entries = reinterpret_cast<
            std::vector<std::pair<std::wstring, std::wstring> >*>(lParam);
        SetWindowLongPtrW(dialog, DWLP_USER, reinterpret_cast<LONG_PTR>(entries));
        if (!ReadUserDictionary(*entries)) {
            ShowDictionaryError(dialog);
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        }
        PopulateDictionaryList(dialog, *entries);
        SendDlgItemMessageW(dialog, IDC_DICTIONARY_READING, EM_LIMITTEXT,
                            kMaxUserWordLength, 0);
        SendDlgItemMessageW(dialog, IDC_DICTIONARY_REGISTERED, EM_LIMITTEXT,
                            kMaxUserWordLength, 0);
        EnableWindow(GetDlgItem(dialog, IDC_DICTIONARY_DELETE), FALSE);
        EnableWindow(GetDlgItem(dialog, IDC_DICTIONARY_UPDATE), FALSE);
        return TRUE;
    }
    if (!entries)
        return FALSE;

    if (message == WM_COMMAND) {
        const WORD control = LOWORD(wParam);
        const WORD notification = HIWORD(wParam);
        if (control == IDC_DICTIONARY_ENTRIES &&
            notification == LBN_SELCHANGE) {
            const LRESULT selection = SendDlgItemMessageW(
                dialog, IDC_DICTIONARY_ENTRIES, LB_GETCURSEL, 0, 0);
            const bool valid = selection >= 0 &&
                static_cast<size_t>(selection) < entries->size();
            EnableWindow(GetDlgItem(dialog, IDC_DICTIONARY_DELETE), valid);
            EnableWindow(GetDlgItem(dialog, IDC_DICTIONARY_UPDATE), valid);
            if (valid) {
                SetDlgItemTextW(dialog, IDC_DICTIONARY_READING,
                                (*entries)[selection].first.c_str());
                SetDlgItemTextW(dialog, IDC_DICTIONARY_REGISTERED,
                                (*entries)[selection].second.c_str());
            }
            return TRUE;
        }
        if ((control == IDC_DICTIONARY_ADD ||
             control == IDC_DICTIONARY_UPDATE) &&
            notification == BN_CLICKED) {
            WCHAR reading[kMaxUserWordLength + 1] = {0};
            WCHAR registered[kMaxUserWordLength + 1] = {0};
            GetDlgItemTextW(dialog, IDC_DICTIONARY_READING, reading,
                            kMaxUserWordLength + 1);
            GetDlgItemTextW(dialog, IDC_DICTIONARY_REGISTERED, registered,
                            kMaxUserWordLength + 1);
            if (!reading[0] || !registered[0]) {
                MessageBoxW(dialog, L"Enter both a reading and a registered word.",
                            L"MZ-IMEKO Dictionary", MB_OK | MB_ICONINFORMATION);
                return TRUE;
            }

            const LRESULT selection = SendDlgItemMessageW(
                dialog, IDC_DICTIONARY_ENTRIES, LB_GETCURSEL, 0, 0);
            const bool updating = control == IDC_DICTIONARY_UPDATE;
            if (updating &&
                (selection < 0 ||
                 static_cast<size_t>(selection) >= entries->size()))
                return TRUE;
            std::wstring oldReading, oldRegistered;
            if (updating) {
                oldReading = (*entries)[selection].first;
                oldRegistered = (*entries)[selection].second;
            }
            if (!ImeRegisterWord(NULL, reading, 0, registered)) {
                ShowDictionaryError(dialog);
                return TRUE;
            }
            if (updating &&
                (oldReading != reading || oldRegistered != registered) &&
                !ImeUnregisterWord(NULL, oldReading.c_str(), 0,
                                   oldRegistered.c_str())) {
                ShowDictionaryError(dialog);
                return TRUE;
            }
            entries->clear();
            if (!ReadUserDictionary(*entries)) {
                ShowDictionaryError(dialog);
                return TRUE;
            }
            PopulateDictionaryList(dialog, *entries);
            for (size_t i = 0; i < entries->size(); ++i) {
                if ((*entries)[i].first == reading &&
                    (*entries)[i].second == registered) {
                    SendDlgItemMessageW(dialog, IDC_DICTIONARY_ENTRIES,
                                        LB_SETCURSEL, i, 0);
                    EnableWindow(GetDlgItem(dialog, IDC_DICTIONARY_DELETE), TRUE);
                    EnableWindow(GetDlgItem(dialog, IDC_DICTIONARY_UPDATE), TRUE);
                    break;
                }
            }
            return TRUE;
        }
        if (control == IDC_DICTIONARY_DELETE && notification == BN_CLICKED) {
            const LRESULT selection = SendDlgItemMessageW(
                dialog, IDC_DICTIONARY_ENTRIES, LB_GETCURSEL, 0, 0);
            if (selection < 0 ||
                static_cast<size_t>(selection) >= entries->size())
                return TRUE;
            const std::pair<std::wstring, std::wstring> entry =
                (*entries)[selection];
            if (!ImeUnregisterWord(NULL, entry.first.c_str(), 0,
                                   entry.second.c_str())) {
                ShowDictionaryError(dialog);
                return TRUE;
            }
            entries->clear();
            if (!ReadUserDictionary(*entries)) {
                ShowDictionaryError(dialog);
                return TRUE;
            }
            PopulateDictionaryList(dialog, *entries);
            SetDlgItemTextW(dialog, IDC_DICTIONARY_READING, L"");
            SetDlgItemTextW(dialog, IDC_DICTIONARY_REGISTERED, L"");
            EnableWindow(GetDlgItem(dialog, IDC_DICTIONARY_DELETE), FALSE);
            EnableWindow(GetDlgItem(dialog, IDC_DICTIONARY_UPDATE), FALSE);
            return TRUE;
        }
        if (control == IDOK || control == IDCANCEL) {
            EndDialog(dialog, control);
            return TRUE;
        }
    }
    return FALSE;
}

bool GetHanjaCandidates(const std::wstring& source,
                        std::vector<std::wstring>& candidates)
{
    std::vector<std::pair<std::wstring, std::wstring> > dictionary;
    if (!ReadUserDictionary(dictionary))
        return false;
    candidates = HanjaCandidates(source, dictionary);
    return true;
}

bool StoreCandidates(HIMC himc, const std::vector<std::wstring>& candidates,
                     DWORD selection)
{
    if (candidates.empty() || candidates.size() > 32 ||
        selection >= candidates.size())
        return false;

    const DWORD listHeaderSize = sizeof(CANDIDATELIST) +
        static_cast<DWORD>(candidates.size() - 1) * sizeof(DWORD);
    DWORD listSize = listHeaderSize;
    for (std::vector<std::wstring>::const_iterator it = candidates.begin();
         it != candidates.end(); ++it) {
        listSize += static_cast<DWORD>((it->size() + 1) * sizeof(WCHAR));
    }
    const DWORD totalSize = sizeof(CANDIDATEINFO) + listSize;

    MzInputContext* context = ImmLockIMC(himc);
    if (!context)
        return false;
    HIMCC handle = context->hCandInfo
        ? ImmReSizeIMCC(context->hCandInfo, totalSize)
        : ImmCreateIMCC(totalSize);
    if (handle)
        context->hCandInfo = handle;
    ImmUnlockIMC(himc);
    if (!handle)
        return false;

    BYTE* buffer = static_cast<BYTE*>(ImmLockIMCC(handle));
    if (!buffer)
        return false;
    std::memset(buffer, 0, totalSize);
    CANDIDATEINFO* info = reinterpret_cast<CANDIDATEINFO*>(buffer);
    info->dwSize = totalSize;
    info->dwCount = 1;
    info->dwOffset[0] = sizeof(CANDIDATEINFO);

    CANDIDATELIST* list = reinterpret_cast<CANDIDATELIST*>(
        buffer + sizeof(CANDIDATEINFO));
    list->dwSize = listSize;
    list->dwStyle = IME_CAND_READ;
    list->dwCount = static_cast<DWORD>(candidates.size());
    list->dwSelection = selection;
    list->dwPageStart = (selection / kCandidatePageSize) * kCandidatePageSize;
    const DWORD remaining = static_cast<DWORD>(candidates.size()) -
                            list->dwPageStart;
    list->dwPageSize = remaining < kCandidatePageSize
        ? remaining : kCandidatePageSize;

    DWORD offset = listHeaderSize;
    for (DWORD i = 0; i < candidates.size(); ++i) {
        list->dwOffset[i] = offset;
        const std::wstring& candidate = candidates[i];
        const DWORD bytes = static_cast<DWORD>(
            (candidate.size() + 1) * sizeof(WCHAR));
        std::memcpy(reinterpret_cast<BYTE*>(list) + offset,
                    candidate.c_str(), bytes);
        offset += bytes;
    }
    return ImmUnlockIMCC(handle) != FALSE;
}

bool HasCandidates(HIMC himc)
{
    ImePrivate* data = LockPrivate(himc);
    if (!data)
        return false;
    const bool active = data->candidateCount > 1;
    UnlockPrivate(himc);
    return active;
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
    if (key == VK_RMENU)
        return !IsModifierPressed(state, VK_CONTROL) &&
               !IsModifierPressed(state, VK_LMENU);
    if (key == VK_RCONTROL)
        return HasKeys(himc) && !HasCandidates(himc) &&
               !IsModifierPressed(state, VK_LCONTROL) &&
               !IsModifierPressed(state, VK_MENU);
    if (IsModifierPressed(state, VK_CONTROL) ||
        IsModifierPressed(state, VK_MENU))
        return false;
    if (HasCandidates(himc)) {
        return key == VK_UP || key == VK_DOWN || key == VK_RETURN ||
               key == VK_SPACE || key == VK_ESCAPE ||
               key == VK_PRIOR || key == VK_NEXT ||
               (key >= '0' && key <= '9');
    }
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
               key == VK_HANJA || IsPrintableSeparator(key);
    }
    return false;
}

bool FinishComposition(HIMC himc, ImePrivate* data, MzTransMsgList* list,
                       UINT capacity, UINT& count, const std::wstring& text)
{
    if (!text.empty() && !StoreComposition(himc, text, true))
        return false;
    if (data->candidateCount > 1)
        AddMessage(list, capacity, count, WM_IME_NOTIFY,
                   IMN_CLOSECANDIDATE, 1);
    if (!text.empty()) {
        AddMessage(list, capacity, count, WM_IME_COMPOSITION, 0,
                   GCS_RESULTSTR | GCS_RESULTCLAUSE);
    }
    ClearKeys(data);
    data->candidateCount = 0;
    AddMessage(list, capacity, count, WM_IME_ENDCOMPOSITION);
    return true;
}

void CloseCandidates(ImePrivate* data, MzTransMsgList* list, UINT capacity,
                     UINT& count)
{
    if (data->candidateCount > 1)
        AddMessage(list, capacity, count, WM_IME_NOTIFY,
                   IMN_CLOSECANDIDATE, 1);
    data->candidateCount = 0;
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
    info->fdwConversionCaps = IME_CMODE_NATIVE;
    info->fdwSentenceCaps = 0;
    info->fdwUICaps = 0;
    info->fdwSCSCaps = 0;
    info->fdwSelectCaps = SELECT_CAP_CONVERSION;
    return SUCCEEDED(StringCchCopyW(className, 64, L"MZIMEKO"));
}

DWORD WINAPI ImeConversionList(HIMC, LPCWSTR source, LPVOID destination,
                               DWORD bufferLength, UINT flags)
{
    if (!source || flags != GCL_CONVERSION)
        return 0;
    std::vector<std::wstring> candidates;
    if (!GetHanjaCandidates(source, candidates))
        return 0;
    if (candidates.size() < 2)
        return 0;

    const DWORD headerSize = sizeof(CANDIDATELIST) +
        static_cast<DWORD>(candidates.size() - 1) * sizeof(DWORD);
    DWORD required = headerSize;
    for (std::vector<std::wstring>::const_iterator it = candidates.begin();
         it != candidates.end(); ++it)
        required += static_cast<DWORD>((it->size() + 1) * sizeof(WCHAR));

    if (destination && bufferLength >= required) {
        BYTE* buffer = static_cast<BYTE*>(destination);
        std::memset(buffer, 0, required);
        CANDIDATELIST* list = reinterpret_cast<CANDIDATELIST*>(buffer);
        list->dwSize = required;
        list->dwStyle = IME_CAND_READ;
        list->dwCount = static_cast<DWORD>(candidates.size());
        list->dwSelection = 0;
        list->dwPageStart = 0;
        list->dwPageSize = static_cast<DWORD>(candidates.size());
        DWORD offset = headerSize;
        for (DWORD i = 0; i < candidates.size(); ++i) {
            list->dwOffset[i] = offset;
            const std::wstring& candidate = candidates[i];
            const DWORD bytes = static_cast<DWORD>(
                (candidate.size() + 1) * sizeof(WCHAR));
            std::memcpy(buffer + offset, candidate.c_str(), bytes);
            offset += bytes;
        }
    }
    return required;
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

    if (data->candidateCount > 1 && !IsHangulToggleKey(key)) {
        std::vector<std::wstring> candidates;
        if (!GetHanjaCandidates(MakeComposer(*data).Text(), candidates)) {
            UnlockPrivate(himc);
            list->uMsgCount = 0;
            return 0;
        }
        if (key == VK_ESCAPE) {
            CloseCandidates(data, list, capacity, count);
        } else if (key == VK_UP || key == VK_DOWN ||
                   key == VK_PRIOR || key == VK_NEXT) {
            if (key == VK_UP) {
                data->candidateIndex = data->candidateIndex == 0
                    ? data->candidateCount - 1 : data->candidateIndex - 1;
            } else if (key == VK_DOWN) {
                data->candidateIndex =
                    (data->candidateIndex + 1) % data->candidateCount;
            } else if (key == VK_PRIOR) {
                data->candidateIndex =
                    data->candidateIndex > kCandidatePageSize
                    ? data->candidateIndex - kCandidatePageSize : 0;
            } else {
                const DWORD next = data->candidateIndex +
                                   kCandidatePageSize;
                data->candidateIndex = next < data->candidateCount
                    ? next : data->candidateCount - 1;
            }
            if (StoreCandidates(himc, candidates, data->candidateIndex))
                AddMessage(list, capacity, count, WM_IME_NOTIFY,
                           IMN_CHANGECANDIDATE, 1);
        } else {
            DWORD selection = data->candidateIndex;
            bool commit = key == VK_RETURN || key == VK_SPACE;
            if (key >= '1' && key <= '9') {
                const DWORD pageStart =
                    (data->candidateIndex / kCandidatePageSize) *
                    kCandidatePageSize;
                selection = pageStart + key - '1';
                commit = selection < data->candidateCount;
            } else if (key == '0') {
                const DWORD pageStart =
                    (data->candidateIndex / kCandidatePageSize) *
                    kCandidatePageSize;
                selection = pageStart + 9;
                commit = selection < data->candidateCount;
            }
            if (commit && selection < candidates.size()) {
                const std::wstring result = candidates[selection];
                if (!FinishComposition(himc, data, list, capacity, count,
                                       result)) {
                    UnlockPrivate(himc);
                    list->uMsgCount = 0;
                    return 0;
                }
            }
        }
        UnlockPrivate(himc);
        list->uMsgCount = count;
        return count;
    }

    if (IsHangulToggleKey(key)) {
        CloseCandidates(data, list, capacity, count);
        if (data->keyCount) {
            HangulComposer pending = MakeComposer(*data);
            FinishComposition(himc, data, list, capacity, count,
                              pending.Text());
        }
        UnlockPrivate(himc);
        MzInputContext* context = ImmLockIMC(himc);
        if (context) {
            const BOOL open = context->fOpen;
            DWORD conversion = context->fdwConversion;
            const DWORD sentence = context->fdwSentence;
            if (open)
                conversion ^= IME_CMODE_NATIVE;
            else
                conversion |= IME_CMODE_NATIVE;
            ImmUnlockIMC(himc);
            ImmSetConversionStatus(himc, conversion, sentence);
            if (!open)
                ImmSetOpenStatus(himc, TRUE);
        }
        list->uMsgCount = count;
        return count;
    }

    HangulComposer composer = MakeComposer(*data);
    if (IsHanjaKey(key) && data->keyCount) {
        std::vector<std::wstring> candidates;
        if (!GetHanjaCandidates(composer.Text(), candidates)) {
            UnlockPrivate(himc);
            list->uMsgCount = 0;
            return 0;
        }
        if (candidates.size() > 1 &&
            StoreCandidates(himc, candidates, 0)) {
            data->candidateIndex = 0;
            data->candidateCount = static_cast<DWORD>(candidates.size());
            AddMessage(list, capacity, count, WM_IME_NOTIFY,
                       IMN_OPENCANDIDATE, 1);
        }
        UnlockPrivate(himc);
        list->uMsgCount = count;
        return count;
    }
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
        if (!HangulComposer::ReduceKeyOnBackspace(
                data->keys[data->keyCount - 1]))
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
        const bool hasCandidates = data->candidateCount > 1;
        const bool commit = index == CPS_COMPLETE;
        if (!hasKeys) {
            data->candidateCount = 0;
            UnlockPrivate(himc);
            if (hasCandidates)
                return GenerateMessage(himc, WM_IME_NOTIFY,
                                       IMN_CLOSECANDIDATE, 1);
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
        data->candidateCount = 0;
        UnlockPrivate(himc);
        if (hasCandidates &&
            !GenerateMessage(himc, WM_IME_NOTIFY, IMN_CLOSECANDIDATE, 1))
            return FALSE;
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

BOOL WINAPI ImeConfigure(HKL, HWND parent, DWORD mode, LPVOID)
{
    if (mode != IME_CONFIG_GENERAL && mode != IME_CONFIG_REGISTERWORD)
        return FALSE;
    std::vector<std::pair<std::wstring, std::wstring> > entries;
    return DialogBoxParamW(g_hInstance, MAKEINTRESOURCEW(IDD_DICTIONARY_EDITOR),
                           parent, DictionaryEditorProc,
                           reinterpret_cast<LPARAM>(&entries)) != -1;
}

BOOL WINAPI ImeRegisterWord(HKL, LPCWSTR reading, DWORD style,
                            LPCWSTR registered)
{
    if (!reading || !registered || style != 0 ||
        !reading[0] || !registered[0] ||
        std::wcslen(reading) > kMaxUserWordLength ||
        std::wcslen(registered) > kMaxUserWordLength)
        return FALSE;

    HKEY root = NULL;
    LONG result = RegCreateKeyExW(HKEY_CURRENT_USER, kUserDictionaryKey, 0,
                                  NULL, REG_OPTION_NON_VOLATILE,
                                  KEY_CREATE_SUB_KEY, NULL, &root, NULL);
    if (result != ERROR_SUCCESS)
        return FALSE;
    HKEY readingKey = NULL;
    result = RegCreateKeyExW(root, reading, 0, NULL, REG_OPTION_NON_VOLATILE,
                             KEY_SET_VALUE, NULL, &readingKey, NULL);
    RegCloseKey(root);
    if (result != ERROR_SUCCESS)
        return FALSE;
    result = RegSetValueExW(readingKey, registered, 0, REG_SZ,
                            reinterpret_cast<const BYTE*>(L""),
                            sizeof(WCHAR));
    RegCloseKey(readingKey);
    return result == ERROR_SUCCESS;
}

BOOL WINAPI ImeUnregisterWord(HKL, LPCWSTR reading, DWORD style,
                              LPCWSTR registered)
{
    if (!reading || !registered || style != 0 ||
        !reading[0] || !registered[0])
        return FALSE;
    HKEY root = NULL;
    LONG result = RegOpenKeyExW(HKEY_CURRENT_USER, kUserDictionaryKey, 0,
                                KEY_ENUMERATE_SUB_KEYS, &root);
    if (result != ERROR_SUCCESS)
        return FALSE;
    HKEY readingKey = NULL;
    result = RegOpenKeyExW(root, reading, 0, KEY_SET_VALUE, &readingKey);
    RegCloseKey(root);
    if (result != ERROR_SUCCESS)
        return FALSE;
    result = RegDeleteValueW(readingKey, registered);
    RegCloseKey(readingKey);
    return result == ERROR_SUCCESS;
}

UINT WINAPI ImeGetRegisterWordStyle(HKL, UINT, LPVOID)
{
    return 0;
}

UINT WINAPI ImeEnumRegisterWord(HKL, REGISTERWORDENUMPROCW callback,
                                LPCWSTR readingFilter, DWORD style,
                                LPCWSTR registeredFilter, LPVOID data)
{
    if (!callback || style != 0)
        return 0;
    std::vector<std::pair<std::wstring, std::wstring> > entries;
    if (!ReadUserDictionary(entries))
        return 0;
    UINT count = 0;
    for (std::vector<std::pair<std::wstring, std::wstring> >::const_iterator it =
             entries.begin();
         it != entries.end(); ++it) {
        if (readingFilter && it->first != readingFilter)
            continue;
        if (registeredFilter && it->second != registeredFilter)
            continue;
        ++count;
        if (!callback(it->first.c_str(), 0, it->second.c_str(), data))
            break;
    }
    return count;
}

}

extern "C" BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
        g_hInstance = instance;
    return TRUE;
}
