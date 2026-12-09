#include "hanja.h"

#include <algorithm>

namespace {
struct DictionaryEntry {
    const wchar_t* hangul;
    const wchar_t* hanja;
};

const std::vector<std::wstring>::size_type kMaxCandidates = 32;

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
    { L"문화재", L"文化財" },
    { L"언어", L"言語" },
    { L"문학", L"文學" },
    { L"문자", L"文字" },
    { L"단어", L"單語" },
    { L"문장", L"文章" },
    { L"역사", L"歷史" },
    { L"경제", L"經濟" },
    { L"금융", L"金融" },
    { L"산업", L"産業" },
    { L"기업", L"企業" },
    { L"사회", L"社會" },
    { L"정치", L"政治" },
    { L"민주", L"民主" },
    { L"정부", L"政府" },
    { L"국회", L"國會" },
    { L"대통령", L"大統領" },
    { L"국가", L"國家" },
    { L"국민", L"國民" },
    { L"국어", L"國語" },
    { L"한국인", L"韓國人" },
    { L"일본", L"日本" },
    { L"중국", L"中國" },
    { L"미국", L"美國" },
    { L"영국", L"英國" },
    { L"시간", L"時間" },
    { L"인간", L"人間" },
    { L"세계", L"世界" },
    { L"문제", L"問題" },
    { L"방법", L"方法" },
    { L"결과", L"結果" },
    { L"목적", L"目的" },
    { L"기본", L"基本" },
    { L"내용", L"內容" },
    { L"정보", L"情報" },
    { L"전화", L"電話" },
    { L"병원", L"病院" },
    { L"의학", L"醫學" },
    { L"건강", L"健康" },
    { L"가족", L"家族" },
    { L"친구", L"親舊" },
    { L"음악", L"音樂" },
    { L"영화", L"映畫" },
    { L"신문", L"新聞" },
    { L"방송", L"放送" },
    { L"자동차", L"自動車" },
    { L"교통", L"交通" },
    { L"도로", L"道路" },
    { L"공항", L"空港" },
    { L"기차", L"汽車" },
    { L"비행기", L"飛行機" },
    { L"은행", L"銀行" },
    { L"시장", L"市場" },
    { L"회사", L"會社" },
    { L"대학교", L"大學校" },
    { L"중학교", L"中學校" },
    { L"고등학교", L"高等學校" },
    { L"초등학교", L"初等學校" },
    { L"사전", L"辭典" },
    { L"서울", L"首爾" }
};

void AddCandidate(std::vector<std::wstring>& candidates,
                  const std::wstring& candidate)
{
    if (candidates.size() < kMaxCandidates &&
        std::find(candidates.begin(), candidates.end(), candidate) ==
            candidates.end())
        candidates.push_back(candidate);
}
}

std::vector<std::wstring> HanjaCandidates(const std::wstring& hangul)
{
    const std::vector<std::pair<std::wstring, std::wstring> > userDictionary;
    return HanjaCandidates(hangul, userDictionary);
}

std::vector<std::wstring> HanjaCandidates(
    const std::wstring& hangul,
    const std::vector<std::pair<std::wstring, std::wstring> >& userDictionary)
{
    std::vector<std::wstring> candidates;
    if (hangul.empty())
        return candidates;

    candidates.push_back(hangul);
    for (std::vector<std::pair<std::wstring, std::wstring> >::const_iterator it =
             userDictionary.begin();
         it != userDictionary.end(); ++it) {
        if (hangul == it->first)
            AddCandidate(candidates, it->second);
    }
    for (unsigned int i = 0;
         i < sizeof(kDictionary) / sizeof(kDictionary[0]); ++i) {
        if (hangul == kDictionary[i].hangul)
            AddCandidate(candidates, kDictionary[i].hanja);
    }
    for (std::vector<std::pair<std::wstring, std::wstring> >::const_iterator it =
             userDictionary.begin();
         it != userDictionary.end(); ++it) {
        std::wstring::size_type position = hangul.find(it->first);
        while (position != std::wstring::npos &&
               candidates.size() < kMaxCandidates) {
            std::wstring candidate = hangul;
            candidate.replace(position, it->first.size(), it->second);
            AddCandidate(candidates, candidate);
            position = hangul.find(it->first, position + 1);
        }
    }
    for (unsigned int i = 0;
         i < sizeof(kDictionary) / sizeof(kDictionary[0]); ++i) {
        const std::wstring source = kDictionary[i].hangul;
        std::wstring::size_type position = hangul.find(source);
        while (position != std::wstring::npos &&
               candidates.size() < kMaxCandidates) {
            std::wstring candidate = hangul;
            candidate.replace(position, source.size(), kDictionary[i].hanja);
            AddCandidate(candidates, candidate);
            position = hangul.find(source, position + 1);
        }
    }
    return candidates;
}
