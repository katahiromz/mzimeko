#include "hangul.h"

#include <cassert>

int main()
{
    HangulComposer composer;
    for (wchar_t key : L"rkskek") {
        if (key)
            composer.Feed(key);
    }
    assert(composer.Text() == L"가나다");

    composer.Clear();
    for (wchar_t key : L"rhk") {
        if (key)
            composer.Feed(key);
    }
    assert(composer.Text() == L"과");

    composer.Clear();
    for (wchar_t key : L"rkrk") {
        if (key)
            composer.Feed(key);
    }
    assert(composer.Text() == L"가가");

    composer.Clear();
    for (wchar_t key : L"rkr") {
        if (key)
            composer.Feed(key);
    }
    assert(composer.Text() == L"각");
    assert(composer.Backspace());
    assert(composer.Text() == L"가");
    assert(composer.Backspace());
    assert(composer.Text() == L"ㄱ");
    assert(composer.Backspace());
    assert(composer.Text().empty());

    composer.Clear();
    for (wchar_t key : L"rhkrt") {
        if (key)
            composer.Feed(key);
    }
    assert(composer.Text() == L"곿");

    composer.Clear();
    for (wchar_t key : L"rksk") {
        if (key)
            composer.Feed(key);
    }
    assert(composer.Text() == L"가나");
    assert(composer.Backspace());
    assert(composer.Text() == L"간");

    composer.Clear();
    for (wchar_t key : L"rkrtk") {
        if (key)
            composer.Feed(key);
    }
    assert(composer.Text() == L"각사");

    composer.Clear();
    for (wchar_t key : L"Rk") {
        if (key)
            composer.Feed(key);
    }
    assert(composer.Text() == L"까");

    return 0;
}
