#include "hangul.h"

namespace {
const int kNoInitial = -1;
const int kNoVowel = -1;

bool LayoutJamo(HangulKeyboardLayout layout, wchar_t key, wchar_t& jamo)
{
    switch (key) {
    case L'!': jamo = 0x11bd; return true;
    case L'\'': jamo = 0x1110; return true;
    case L'/': jamo = 0x1169; return true;
    case L'0': jamo = 0x110f; return true;
    case L'1': jamo = 0x11c2; return true;
    case L'2': jamo = 0x11bb; return true;
    case L'3': jamo = 0x11b8; return true;
    case L'4': jamo = 0x116d; return true;
    case L'5': jamo = 0x1172; return true;
    case L'6': jamo = 0x1163; return true;
    case L'7': jamo = 0x1168; return true;
    case L'8': jamo = 0x1174; return true;
    case L'9': jamo = 0x116e; return true;
    case L';': jamo = 0x1107; return true;
    case L'A': jamo = 0x11ae; return true;
    case L'C': jamo = layout == HANGUL_KEYBOARD_3_BEOLSIK_390
                            ? 0x11b1 : 0x11bf; return true;
    case L'D': jamo = layout == HANGUL_KEYBOARD_3_BEOLSIK_390
                            ? 0x11b0 : 0x11b2; return true;
    case L'E': jamo = layout == HANGUL_KEYBOARD_3_BEOLSIK_390
                            ? 0x11bf : 0x11ac; return true;
    case L'F': jamo = layout == HANGUL_KEYBOARD_3_BEOLSIK_390
                            ? 0x11a9 : 0x11b1; return true;
    case L'G':
        if (layout != HANGUL_KEYBOARD_3_BEOLSIK_FINAL)
            return false;
        jamo = 0x1164;
        return true;
    case L'Q': jamo = 0x11c1; return true;
    case L'R':
        jamo = layout == HANGUL_KEYBOARD_3_BEOLSIK_390 ? 0x1164 : 0x11b6;
        return true;
    case L'S': jamo = 0x11ad; return true;
    case L'T':
        if (layout != HANGUL_KEYBOARD_3_BEOLSIK_FINAL)
            return false;
        jamo = 0x11b3;
        return true;
    case L'V':
        jamo = layout == HANGUL_KEYBOARD_3_BEOLSIK_390 ? 0x11b6 : 0x11aa;
        return true;
    case L'W': jamo = 0x11c0; return true;
    case L'X': jamo = 0x11b9; return true;
    case L'Z': jamo = 0x11be; return true;
    case L'@':
        if (layout != HANGUL_KEYBOARD_3_BEOLSIK_FINAL)
            return false;
        jamo = 0x11b0;
        return true;
    case L'#':
        if (layout != HANGUL_KEYBOARD_3_BEOLSIK_FINAL)
            return false;
        jamo = 0x11bd;
        return true;
    case L'$':
        if (layout != HANGUL_KEYBOARD_3_BEOLSIK_FINAL)
            return false;
        jamo = 0x11b5;
        return true;
    case L'%':
        if (layout != HANGUL_KEYBOARD_3_BEOLSIK_FINAL)
            return false;
        jamo = 0x11b4;
        return true;
    case L'a': jamo = 0x11bc; return true;
    case L'b': jamo = 0x116e; return true;
    case L'c': jamo = 0x1166; return true;
    case L'd': jamo = 0x1175; return true;
    case L'e': jamo = 0x1167; return true;
    case L'f': jamo = 0x1161; return true;
    case L'g': jamo = 0x1173; return true;
    case L'h': jamo = 0x1102; return true;
    case L'i': jamo = 0x1106; return true;
    case L'j': jamo = 0x110b; return true;
    case L'k': jamo = 0x1100; return true;
    case L'l': jamo = 0x110c; return true;
    case L'm': jamo = 0x1112; return true;
    case L'n': jamo = 0x1109; return true;
    case L'o': jamo = 0x110e; return true;
    case L'p': jamo = 0x1111; return true;
    case L'q': jamo = 0x11ba; return true;
    case L'r': jamo = 0x1162; return true;
    case L's': jamo = 0x11ab; return true;
    case L't': jamo = 0x1165; return true;
    case L'u': jamo = 0x1103; return true;
    case L'v': jamo = 0x1169; return true;
    case L'w': jamo = 0x11af; return true;
    case L'x': jamo = 0x11a8; return true;
    case L'y': jamo = 0x1105; return true;
    case L'z': jamo = 0x11b7; return true;
    default: return false;
    }
}

bool JamoKeys(wchar_t jamo, std::wstring& keys)
{
    static const wchar_t initialKeys[] = {
        L'r', L'R', L's', L'e', L'E', L'f', L'a', L'q', L'Q', L't',
        L'T', L'd', L'w', L'W', L'c', L'z', L'x', L'v', L'g'
    };
    static const wchar_t* vowelKeys[] = {
        L"k", L"o", L"i", L"O", L"j", L"p", L"u", L"P", L"h", L"hk",
        L"ho", L"hl", L"y", L"n", L"nj", L"np", L"nl", L"b", L"m",
        L"ml", L"l"
    };
    static const wchar_t* finalKeys[] = {
        L"", L"r", L"R", L"rt", L"s", L"sw", L"sg", L"e", L"f", L"fr",
        L"fa", L"fq", L"ft", L"fx", L"fv", L"fg", L"a", L"q", L"qt",
        L"t", L"T", L"d", L"w", L"c", L"z", L"x", L"v", L"g"
    };
    if (jamo >= 0x1100 && jamo <= 0x1112) {
        keys.assign(1, initialKeys[jamo - 0x1100]);
    } else if (jamo >= 0x1161 && jamo <= 0x1175) {
        keys = vowelKeys[jamo - 0x1161];
    } else if (jamo >= 0x11a8 && jamo <= 0x11c2) {
        keys = finalKeys[jamo - 0x11a7];
    } else {
        return false;
    }
    return true;
}
}

HangulComposer::HangulComposer(HangulKeyboardLayout layout)
    : layout_(layout)
{
    if (layout_ != HANGUL_KEYBOARD_2_BEOLSIK &&
        layout_ != HANGUL_KEYBOARD_3_BEOLSIK_390 &&
        layout_ != HANGUL_KEYBOARD_3_BEOLSIK_FINAL)
        layout_ = HANGUL_KEYBOARD_2_BEOLSIK;
}

bool HangulComposer::IsConsonant(wchar_t key)
{
    switch (key) {
    case L'r': case L'R': case L's': case L'e': case L'E':
    case L'f': case L'a': case L'q': case L'Q': case L't':
    case L'T': case L'd': case L'w': case L'W': case L'c':
    case L'z': case L'x': case L'v': case L'g':
        return true;
    default:
        return false;
    }
}

bool HangulComposer::IsVowel(wchar_t key)
{
    switch (key) {
    case L'k': case L'o': case L'i': case L'O': case L'j':
    case L'p': case L'u': case L'P': case L'h': case L'y':
    case L'n': case L'b': case L'm': case L'l':
        return true;
    default:
        return false;
    }
}

int HangulComposer::InitialIndex(wchar_t key)
{
    switch (key) {
    case L'r': return 0;  case L'R': return 1;
    case L's': return 2;  case L'e': return 3;
    case L'E': return 4;  case L'f': return 5;
    case L'a': return 6;  case L'q': return 7;
    case L'Q': return 8;  case L't': return 9;
    case L'T': return 10; case L'd': return 11;
    case L'w': return 12; case L'W': return 13;
    case L'c': return 14; case L'z': return 15;
    case L'x': return 16; case L'v': return 17;
    case L'g': return 18;
    default: return kNoInitial;
    }
}

int HangulComposer::VowelIndex(wchar_t key)
{
    switch (key) {
    case L'k': return 0;  case L'o': return 1;
    case L'i': return 2;  case L'O': return 3;
    case L'j': return 4;  case L'p': return 5;
    case L'u': return 6;  case L'P': return 7;
    case L'h': return 8;  case L'y': return 12;
    case L'n': return 13; case L'b': return 17;
    case L'm': return 18; case L'l': return 20;
    default: return kNoVowel;
    }
}

int HangulComposer::FinalIndex(wchar_t key)
{
    switch (key) {
    case L'r': return 1;  case L'R': return 2;
    case L's': return 4;  case L'e': return 7;
    case L'f': return 8;  case L'a': return 16;
    case L'q': return 17; case L't': return 19;
    case L'T': return 20; case L'd': return 21;
    case L'w': return 22; case L'c': return 23;
    case L'z': return 24; case L'x': return 25;
    case L'v': return 26; case L'g': return 27;
    default: return 0;
    }
}

int HangulComposer::CombineInitial(int first, int second)
{
    if (first != second)
        return -1;
    switch (first) {
    case 0: return 1;
    case 3: return 4;
    case 7: return 8;
    case 9: return 10;
    case 12: return 13;
    default: return -1;
    }
}

int HangulComposer::CombineVowel(int first, int second)
{
    if (first == 8) {
        if (second == 0) return 9;
        if (second == 1) return 10;
        if (second == 20) return 11;
    } else if (first == 13) {
        if (second == 4) return 14;
        if (second == 5) return 15;
        if (second == 20) return 16;
    } else if (first == 18 && second == 20) {
        return 19;
    }
    return -1;
}

int HangulComposer::CombineFinal(int first, int second)
{
    if (first == 1 && second == 1) return 2;
    if (first == 1 && second == 19) return 3;
    if (first == 4 && second == 22) return 5;
    if (first == 4 && second == 27) return 6;
    if (first == 8 && second == 1) return 9;
    if (first == 8 && second == 16) return 10;
    if (first == 8 && second == 17) return 11;
    if (first == 8 && second == 19) return 12;
    if (first == 8 && second == 25) return 13;
    if (first == 8 && second == 26) return 14;
    if (first == 8 && second == 27) return 15;
    if (first == 17 && second == 19) return 18;
    return -1;
}

void HangulComposer::SplitFinal(int final, int& first, int& second)
{
    first = 0;
    second = final;
    switch (final) {
    case 2: first = 1; second = 1; break;
    case 3: first = 1; second = 19; break;
    case 5: first = 4; second = 22; break;
    case 6: first = 4; second = 27; break;
    case 9: first = 8; second = 1; break;
    case 10: first = 8; second = 16; break;
    case 11: first = 8; second = 17; break;
    case 12: first = 8; second = 19; break;
    case 13: first = 8; second = 25; break;
    case 14: first = 8; second = 26; break;
    case 15: first = 8; second = 27; break;
    case 18: first = 17; second = 19; break;
    default: break;
    }
}

wchar_t HangulComposer::Compose(const Syllable& syllable)
{
    if (syllable.vowel < 0)
        return CompatibilityConsonant(syllable.initial);
    const int initial = syllable.initial < 0 ? 11 : syllable.initial;
    return static_cast<wchar_t>(0xAC00 + (initial * 21 + syllable.vowel) * 28 + syllable.final);
}

wchar_t HangulComposer::CompatibilityConsonant(int initial)
{
    static const wchar_t consonants[] = {
        0x3131, 0x3132, 0x3134, 0x3137, 0x3138, 0x3139, 0x3141,
        0x3142, 0x3143, 0x3145, 0x3146, 0x3147, 0x3148, 0x3149,
        0x314A, 0x314B, 0x314C, 0x314D, 0x314E
    };
    return initial < 0 || initial >= 19 ? 0 : consonants[initial];
}

void HangulComposer::FinishCurrent()
{
    if (current_.initial >= 0)
        completed_.push_back(Compose(current_));
    current_ = Syllable();
}

void HangulComposer::Apply(wchar_t key)
{
    if (IsConsonant(key)) {
        const int initial = InitialIndex(key);
        const int final = FinalIndex(key);
        if (current_.initial < 0) {
            current_.initial = initial;
            return;
        }
        if (current_.vowel < 0) {
            const int doubled = CombineInitial(current_.initial, initial);
            if (doubled >= 0) {
                current_.initial = doubled;
            } else {
                FinishCurrent();
                current_.initial = initial;
            }
            return;
        }
        if (current_.final == 0 && final != 0) {
            current_.final = final;
            return;
        }
        const int combined = CombineFinal(current_.final, final);
        if (current_.final != 0 && combined >= 0) {
            current_.final = combined;
            return;
        }
        FinishCurrent();
        current_.initial = initial;
        return;
    }

    const int vowel = VowelIndex(key);
    if (current_.initial < 0) {
        current_.initial = 11;
        current_.vowel = vowel;
        return;
    }
    if (current_.vowel < 0) {
        current_.vowel = vowel;
        return;
    }
    if (current_.final == 0) {
        const int combined = CombineVowel(current_.vowel, vowel);
        if (combined >= 0) {
            current_.vowel = combined;
        } else {
            FinishCurrent();
            current_.initial = 11;
            current_.vowel = vowel;
        }
        return;
    }

    int movedInitial = 0;
    int remainingFinal = 0;
    SplitFinal(current_.final, remainingFinal, movedInitial);
    current_.final = remainingFinal;
    FinishCurrent();
    static const int finalToInitial[] = {
        -1, 0, 1, -1, 2, -1, -1, 3, 5, -1, -1, -1, -1, -1,
        -1, -1, 6, 7, -1, 9, 10, 11, 12, 14, 15, 16, 17, 18
    };
    current_.initial = movedInitial < 28 ? finalToInitial[movedInitial] : -1;
    if (current_.initial < 0)
        current_.initial = 11;
    current_.vowel = vowel;
}

void HangulComposer::ApplyKeyboardKey(wchar_t key)
{
    if (layout_ == HANGUL_KEYBOARD_2_BEOLSIK) {
        Apply(key);
        return;
    }
    wchar_t jamo = 0;
    std::wstring strokes;
    if (!LayoutJamo(layout_, key, jamo) || !JamoKeys(jamo, strokes))
        return;
    for (std::wstring::const_iterator it = strokes.begin();
         it != strokes.end(); ++it)
        Apply(*it);
}

void HangulComposer::Rebuild()
{
    completed_.clear();
    current_ = Syllable();
    for (std::vector<wchar_t>::const_iterator it = keys_.begin(); it != keys_.end(); ++it)
        ApplyKeyboardKey(*it);
}

bool HangulComposer::IsValidKey(HangulKeyboardLayout layout, wchar_t key)
{
    if (layout == HANGUL_KEYBOARD_2_BEOLSIK)
        return IsConsonant(key) || IsVowel(key);
    wchar_t jamo = 0;
    std::wstring strokes;
    return (layout == HANGUL_KEYBOARD_3_BEOLSIK_390 ||
            layout == HANGUL_KEYBOARD_3_BEOLSIK_FINAL) &&
        LayoutJamo(layout, key, jamo) && JamoKeys(jamo, strokes);
}

bool HangulComposer::Feed(wchar_t key)
{
    if (!IsValidKey(layout_, key))
        return false;
    keys_.push_back(key);
    Rebuild();
    return true;
}

bool HangulComposer::Backspace()
{
    if (keys_.empty())
        return false;
    if (layout_ == HANGUL_KEYBOARD_2_BEOLSIK &&
        ReduceKeyOnBackspace(keys_.back())) {
        Rebuild();
        return true;
    }
    keys_.pop_back();
    Rebuild();
    return true;
}

bool HangulComposer::ReduceKeyOnBackspace(wchar_t& key)
{
    switch (key) {
    case L'R': key = L'r'; break;
    case L'E': key = L'e'; break;
    case L'Q': key = L'q'; break;
    case L'T': key = L't'; break;
    case L'W': key = L'w'; break;
    default: return false;
    }
    return true;
}

void HangulComposer::Clear()
{
    keys_.clear();
    Rebuild();
}

std::wstring HangulComposer::Text() const
{
    std::wstring text(completed_.begin(), completed_.end());
    if (current_.initial >= 0)
        text.push_back(Compose(current_));
    return text;
}

bool HangulComposer::Empty() const
{
    return keys_.empty();
}
