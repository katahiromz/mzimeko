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
    { L"서울", L"首爾" },
    { L"교사", L"敎師" },
    { L"교실", L"敎室" },
    { L"수업", L"授業" },
    { L"도서관", L"圖書館" },
    { L"독서", L"讀書" },
    { L"작가", L"作家" },
    { L"소설", L"小說" },
    { L"자연", L"自然" },
    { L"자연과학", L"自然科學" },
    { L"철학", L"哲學" },
    { L"수학", L"數學" },
    { L"물리", L"物理" },
    { L"물리학", L"物理學" },
    { L"화학", L"化學" },
    { L"생물", L"生物" },
    { L"지리", L"地理" },
    { L"역사학", L"歷史學" },
    { L"고대", L"古代" },
    { L"근대", L"近代" },
    { L"현대", L"現代" },
    { L"세계사", L"世界史" },
    { L"동양", L"東洋" },
    { L"서양", L"西洋" },
    { L"종교", L"宗敎" },
    { L"예술", L"藝術" },
    { L"미술", L"美術" },
    { L"체육", L"體育" },
    { L"경기", L"競技" },
    { L"축구", L"蹴球" },
    { L"야구", L"野球" },
    { L"농구", L"籠球" },
    { L"배구", L"排球" },
    { L"대화", L"對話" },
    { L"회의", L"會議" },
    { L"회의실", L"會議室" },
    { L"계획", L"計劃" },
    { L"준비", L"準備" },
    { L"노력", L"努力" },
    { L"성공", L"成功" },
    { L"실패", L"失敗" },
    { L"발전", L"發展" },
    { L"변화", L"變化" },
    { L"안전", L"安全" },
    { L"사고", L"事故" },
    { L"경찰", L"警察" },
    { L"소방", L"消防" },
    { L"행정", L"行政" },
    { L"정책", L"政策" },
    { L"법률", L"法律" },
    { L"법원", L"法院" },
    { L"재판", L"裁判" },
    { L"권리", L"權利" },
    { L"의무", L"義務" },
    { L"자유", L"自由" },
    { L"평화", L"平和" },
    { L"전쟁", L"戰爭" },
    { L"국방", L"國防" },
    { L"선거", L"選擧" },
    { L"후보", L"候補" },
    { L"경영", L"經營" },
    { L"경영학", L"經營學" },
    { L"경제학", L"經濟學" },
    { L"국제", L"國際" },
    { L"국제화", L"國際化" },
    { L"국내", L"國內" },
    { L"외국", L"外國" },
    { L"외국인", L"外國人" },
    { L"공업", L"工業" },
    { L"농업", L"農業" },
    { L"기술", L"技術" },
    { L"건축", L"建築" },
    { L"전기", L"電氣" },
    { L"전자", L"電子" },
    { L"통신", L"通信" },
    { L"통계", L"統計" },
    { L"연구", L"硏究" },
    { L"연구소", L"硏究所" },
    { L"질문", L"質問" },
    { L"답변", L"答辯" },
    { L"조사", L"調査" },
    { L"분석", L"分析" },
    { L"자료", L"資料" },
    { L"과정", L"過程" },
    { L"이유", L"理由" },
    { L"효과", L"效果" },
    { L"중요", L"重要" },
    { L"필요", L"必要" },
    { L"충분", L"充分" },
    { L"정확", L"正確" },
    { L"간단", L"簡單" },
    { L"복잡", L"複雜" },
    { L"편리", L"便利" },
    { L"불편", L"不便" },
    { L"관리", L"管理" },
    { L"환경", L"環境" },
    { L"기후", L"氣候" },
    { L"지구", L"地球" },
    { L"태양", L"太陽" },
    { L"동물", L"動物" },
    { L"식물", L"植物" },
    { L"식품", L"食品" },
    { L"음식", L"飮食" },
    { L"요리", L"料理" },
    { L"부모", L"父母" },
    { L"부부", L"夫婦" },
    { L"자녀", L"子女" },
    { L"형제", L"兄弟" },
    { L"결혼", L"結婚" },
    { L"행복", L"幸福" },
    { L"희망", L"希望" },
    { L"미래", L"未來" },
    { L"과거", L"過去" },
    { L"현재", L"現在" },
    { L"생활", L"生活" },
    { L"인생", L"人生" },
    { L"언론", L"言論" },
    { L"신문사", L"新聞社" },
    { L"사진", L"寫眞" },
    { L"여행", L"旅行" },
    { L"관광", L"觀光" },
    { L"여행객", L"旅行客" },
    { L"도시", L"都市" },
    { L"농촌", L"農村" },
    { L"입장", L"入場" },
    { L"출발", L"出發" },
    { L"도착", L"到着" },
    { L"회사원", L"會社員" },
    { L"사원", L"社員" },
    { L"정보화", L"情報化" },
    { L"경제성", L"經濟性" }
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
