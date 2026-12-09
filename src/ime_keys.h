#pragma once

#include <windows.h>

inline bool IsJapaneseHalfFullKey(UINT key, UINT scanCode, int keyboardType,
                                  LANGID systemLanguage, const BYTE* state)
{
    return (keyboardType == 7 ||
            PRIMARYLANGID(systemLanguage) == LANG_JAPANESE) &&
           key == VK_OEM_3 && (scanCode & 0x1ff) == 0x29 &&
           (!state || (!(state[VK_SHIFT] & 0x80) &&
                       !(state[VK_CONTROL] & 0x80) &&
                       !(state[VK_MENU] & 0x80)));
}
