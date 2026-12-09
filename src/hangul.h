#pragma once

#include <string>
#include <vector>

class HangulComposer {
public:
    bool Feed(wchar_t key);
    bool Backspace();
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

    void Rebuild();
    void Apply(wchar_t key);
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
