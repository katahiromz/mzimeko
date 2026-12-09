#include "hangul.h"
#include "hanja.h"

#include <cassert>

static void FeedKeys(HangulComposer& composer, const wchar_t* keys)
{
    for (; *keys; ++keys)
        composer.Feed(*keys);
}

int main()
{
    HangulComposer composer;
    assert(composer.Empty());
    FeedKeys(composer, L"rkskek");
    assert(composer.Text() == L"가나다");

    composer.Clear();
    FeedKeys(composer, L"rhk");
    assert(composer.Text() == L"과");

    composer.Clear();
    FeedKeys(composer, L"rkrk");
    assert(composer.Text() == L"가가");

    composer.Clear();
    FeedKeys(composer, L"rkr");
    assert(composer.Text() == L"각");
    assert(composer.Backspace());
    assert(composer.Text() == L"가");
    assert(composer.Backspace());
    assert(composer.Text() == L"ㄱ");
    assert(composer.Backspace());
    assert(composer.Text().empty());

    composer.Clear();
    FeedKeys(composer, L"rhkrt");
    assert(composer.Text() == L"곿");

    composer.Clear();
    FeedKeys(composer, L"rksk");
    assert(composer.Text() == L"가나");
    assert(composer.Backspace());
    assert(composer.Text() == L"간");

    composer.Clear();
    FeedKeys(composer, L"rkrtk");
    assert(composer.Text() == L"각사");

    composer.Clear();
    FeedKeys(composer, L"Rk");
    assert(composer.Text() == L"까");
    assert(composer.Backspace());
    assert(composer.Text() == L"ㄲ");
    assert(composer.Backspace());
    assert(composer.Text() == L"ㄱ");
    assert(composer.Backspace());
    assert(composer.Text().empty());

    const wchar_t* doubledKeys[] = { L"R", L"E", L"Q", L"T", L"W" };
    const wchar_t* doubledText[] = { L"ㄲ", L"ㄸ", L"ㅃ", L"ㅆ", L"ㅉ" };
    const wchar_t* singleText[] = { L"ㄱ", L"ㄷ", L"ㅂ", L"ㅅ", L"ㅈ" };
    for (unsigned int i = 0; i < sizeof(doubledKeys) / sizeof(doubledKeys[0]); ++i) {
        composer.Clear();
        FeedKeys(composer, doubledKeys[i]);
        assert(composer.Text() == doubledText[i]);
        assert(composer.Backspace());
        assert(composer.Text() == singleText[i]);
    }

    composer.Clear();
    FeedKeys(composer, L"rkT");
    assert(composer.Text() == L"갔");
    assert(composer.Backspace());
    assert(composer.Text() == L"갓");
    assert(composer.Backspace());
    assert(composer.Text() == L"가");

    composer.Clear();
    FeedKeys(composer, L"rhk");
    assert(composer.Text() == L"과");
    assert(composer.Backspace());
    assert(composer.Text() == L"고");
    assert(composer.Backspace());
    assert(composer.Text() == L"ㄱ");

    composer.Clear();
    FeedKeys(composer, L"rkrtk");
    assert(composer.Text() == L"각사");
    assert(composer.Backspace());
    assert(composer.Text() == L"갃");

    std::vector<std::wstring> candidates = HanjaCandidates(L"한국");
    assert(candidates.size() == 2);
    assert(candidates[0] == L"한국");
    assert(candidates[1] == L"韓國");

    candidates = HanjaCandidates(L"대한민국");
    assert(candidates.size() == 2);
    assert(candidates[1] == L"大韓民國");

    candidates = HanjaCandidates(L"한국인");
    assert(candidates.size() == 3);
    assert(candidates[1] == L"韓國人");
    assert(candidates[2] == L"韓國인");

    candidates = HanjaCandidates(L"대학교");
    assert(candidates.size() == 4);
    assert(candidates[1] == L"大學校");
    assert(candidates[2] == L"대學校");
    assert(candidates[3] == L"大學교");

    candidates = HanjaCandidates(L"선생님");
    assert(candidates.size() == 2);
    assert(candidates[1] == L"先生님");

    std::vector<std::pair<std::wstring, std::wstring> > userDictionary;
    userDictionary.push_back(std::make_pair(L"새말", L"新말"));
    candidates = HanjaCandidates(L"새말", userDictionary);
    assert(candidates.size() == 2);
    assert(candidates[1] == L"新말");
    candidates = HanjaCandidates(L"새말사전", userDictionary);
    assert(candidates.size() == 3);
    assert(candidates[1] == L"新말사전");

    composer.Clear();
    FeedKeys(composer, L"gksrnr");
    assert(composer.Text() == L"한국");
    candidates = HanjaCandidates(composer.Text());
    assert(candidates.size() == 2);
    assert(candidates[1] == L"韓國");

    candidates = HanjaCandidates(L"없는단어");
    assert(candidates.size() == 2);
    assert(candidates[0] == L"없는단어");
    assert(candidates[1] == L"없는單語");
    candidates = HanjaCandidates(L"질문");
    assert(candidates.size() == 2);
    assert(candidates[1] == L"質問");
    candidates = HanjaCandidates(L"대화");
    assert(candidates.size() == 2);
    assert(candidates[1] == L"對話");
    assert(HanjaCandidates(L"").empty());

    HangulComposer composer390(HANGUL_KEYBOARD_3_BEOLSIK_390);
    FeedKeys(composer390, L"mfskbx");
    assert(composer390.Text() == L"한국");
    composer390.Clear();
    FeedKeys(composer390, L"kfF");
    assert(composer390.Text() == L"갂");
    composer390.Clear();
    FeedKeys(composer390, L"1f");
    assert(composer390.Text() == L"하");

    HangulComposer composerFinal(HANGUL_KEYBOARD_3_BEOLSIK_FINAL);
    FeedKeys(composerFinal, L"mfskbx");
    assert(composerFinal.Text() == L"한국");
    composerFinal.Clear();
    FeedKeys(composerFinal, L"kfF");
    assert(composerFinal.Text() == L"갊");
    assert(composerFinal.Backspace());
    assert(composerFinal.Text() == L"가");
    composerFinal.Clear();
    FeedKeys(composerFinal, L"kf@");
    assert(composerFinal.Text() == L"갉");
    assert(composerFinal.Backspace());
    assert(composerFinal.Text() == L"가");
    composerFinal.Clear();
    FeedKeys(composerFinal, L"G");
    assert(composerFinal.Text() == L"얘");

    return 0;
}
