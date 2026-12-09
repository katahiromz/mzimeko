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

    std::vector<std::wstring> candidates = HanjaCandidates(L"한국");
    assert(candidates.size() == 2);
    assert(candidates[0] == L"한국");
    assert(candidates[1] == L"韓國");

    candidates = HanjaCandidates(L"대한민국");
    assert(candidates.size() == 2);
    assert(candidates[1] == L"大韓民國");

    composer.Clear();
    FeedKeys(composer, L"gksrnr");
    assert(composer.Text() == L"한국");
    candidates = HanjaCandidates(composer.Text());
    assert(candidates.size() == 2);
    assert(candidates[1] == L"韓國");

    candidates = HanjaCandidates(L"없는단어");
    assert(candidates.size() == 1);
    assert(candidates[0] == L"없는단어");
    assert(HanjaCandidates(L"").empty());

    return 0;
}
