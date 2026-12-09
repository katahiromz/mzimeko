#pragma once

#include <string>
#include <utility>
#include <vector>

std::vector<std::wstring> HanjaCandidates(const std::wstring& hangul);
std::vector<std::wstring> HanjaCandidates(
    const std::wstring& hangul,
    const std::vector<std::pair<std::wstring, std::wstring> >& userDictionary);
