#include "hanja.h"

namespace {
struct DictionaryEntry {
    const wchar_t* hangul;
    const wchar_t* hanja;
};

const DictionaryEntry kDictionary[] = {
    { L"한국", L"韓國" },
    { L"한국어", L"韓國語" },
    { L"대한민국", L"大韓民國" },
    { L"학교", L"學校" },
    { L"학생", L"學生" },
    { L"선생", L"先生" },
    { L"대학", L"大學" },
    { L"교육", L"敎育" },
    { L"과학", L"科學" },
    { L"문화", L"文化" },
    { L"역사", L"歷史" },
    { L"경제", L"經濟" },
    { L"사회", L"社會" },
    { L"정치", L"政治" },
    { L"국가", L"國家" },
    { L"시간", L"時間" },
    { L"인간", L"人間" },
    { L"세계", L"世界" },
    { L"문제", L"問題" },
    { L"정보", L"情報" },
    { L"전화", L"電話" },
    { L"자동차", L"自動車" },
    { L"회사", L"會社" },
    { L"서울", L"首爾" }
};
}

std::vector<std::wstring> HanjaCandidates(const std::wstring& hangul)
{
    std::vector<std::wstring> candidates;
    if (hangul.empty())
        return candidates;

    candidates.push_back(hangul);
    for (unsigned int i = 0;
         i < sizeof(kDictionary) / sizeof(kDictionary[0]); ++i) {
        if (hangul == kDictionary[i].hangul)
            candidates.push_back(kDictionary[i].hanja);
    }
    return candidates;
}
