#pragma once

#include <string>
#include <vector>

enum HangulKeyboardLayout {
    HANGUL_KEYBOARD_2_BEOLSIK = 0,
    HANGUL_KEYBOARD_3_BEOLSIK_390 = 1,
    HANGUL_KEYBOARD_3_BEOLSIK_FINAL = 2
};

class HangulComposer {
public:
    explicit HangulComposer(
        HangulKeyboardLayout layout = HANGUL_KEYBOARD_2_BEOLSIK);
    bool Feed(wchar_t key);
    bool Backspace();
    static bool IsValidKey(HangulKeyboardLayout layout, wchar_t key);
    static bool ReduceKeyOnBackspace(wchar_t& key);
    void Clear();
    std::wstring Text() const;
    bool Empty() const;

private:
    struct Syllable {
        Syllable() : initial(-1), vowel(-1), final(0) {}
        int initial;
        int vowel;
        int final;
    };

    std::vector<wchar_t> keys_;
    std::vector<wchar_t> completed_;
    Syllable current_;
    HangulKeyboardLayout layout_;

    void Rebuild();
    void Apply(wchar_t key);
    void ApplyKeyboardKey(wchar_t key);
    void FinishCurrent();
    static bool IsConsonant(wchar_t key);
    static bool IsVowel(wchar_t key);
    static int InitialIndex(wchar_t key);
    static int VowelIndex(wchar_t key);
    static int FinalIndex(wchar_t key);
    static wchar_t Compose(const Syllable& syllable);
    static wchar_t CompatibilityConsonant(int initial);
    static int CombineInitial(int first, int second);
    static int CombineVowel(int first, int second);
    static int CombineFinal(int first, int second);
    static void SplitFinal(int final, int& first, int& second);
};
