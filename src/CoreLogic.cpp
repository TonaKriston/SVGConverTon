#include "CoreLogic.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <windows.h>
#include <QFile>
#include <QString>
#include <QByteArray>

namespace fs = std::filesystem;

std::wstring Utf8ToWstring(const std::string& str) {
    if (str.empty()) return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

std::string WstringToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

static std::wstring ToLowerW(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), ::towlower);
    return s;
}

std::vector<std::wstring> CoreLogic::FindImageFiles(
    const std::wstring& rootDir,
    bool recursive,
    const std::vector<std::wstring>& extensions)
{
    std::vector<std::wstring> result;
    if (!fs::exists(rootDir) || !fs::is_directory(rootDir)) return result;

    // Нормализуем расширения к нижнему регистру с ведущей точкой
    std::vector<std::wstring> normExts;
    normExts.reserve(extensions.size());
    for (auto e : extensions) {
        if (e.empty()) continue;
        if (e[0] != L'.') e = L"." + e;
        normExts.push_back(ToLowerW(e));
    }

    auto checkEntry = [&](const fs::directory_entry& entry) {
        if (!entry.is_regular_file()) return;
        std::wstring ext = ToLowerW(entry.path().extension().wstring());
        if (std::find(normExts.begin(), normExts.end(), ext) != normExts.end()) {
            result.push_back(entry.path().wstring());
        }
    };

    if (recursive) {
        for (const auto& entry : fs::recursive_directory_iterator(rootDir)) {
            checkEntry(entry);
        }
    } else {
        for (const auto& entry : fs::directory_iterator(rootDir)) {
            checkEntry(entry);
        }
    }
    return result;
}

bool CoreLogic::SafeDeleteOriginal(const std::wstring& srcPath,
                                   const std::wstring& svgPath,
                                   std::wstring& outError)
{
    if (!fs::exists(svgPath)) {
        outError = L"SVG файл не был создан.";
        return false;
    }
    if (fs::file_size(svgPath) == 0) {
        outError = L"SVG файл имеет размер 0 байт.";
        return false;
    }

    std::error_code ec;
    if (!fs::remove(srcPath, ec)) {
        outError = L"Ошибка при удалении файла: " +
                   std::wstring(ec.message().begin(), ec.message().end());
        return false;
    }
    return true;
}

std::wstring CoreLogic::ReadFileWithEncoding(const std::wstring& path, std::string& outEncoding) {
    QFile file(QString::fromStdWString(path));
    if (!file.open(QIODevice::ReadOnly)) return L"";

    QByteArray data = file.readAll();
    file.close();

    std::string content(data.constData(), data.size());
    if (content.empty()) return L"";

    if (content.size() >= 3 &&
        (unsigned char)content[0] == 0xEF &&
        (unsigned char)content[1] == 0xBB &&
        (unsigned char)content[2] == 0xBF) {
        outEncoding = "UTF-8-BOM";
        std::string body = content.substr(3);
        return Utf8ToWstring(body);
    }

    int check = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                    content.data(), (int)content.size(), nullptr, 0);
    if (check > 0) {
        outEncoding = "UTF-8";
        return Utf8ToWstring(content);
    }

    outEncoding = "CP1251";
    int size_needed = MultiByteToWideChar(1251, 0, content.data(),
                                          (int)content.size(), nullptr, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(1251, 0, content.data(), (int)content.size(),
                        &wstrTo[0], size_needed);
    return wstrTo;
}

bool CoreLogic::WriteFileWithEncoding(const std::wstring& path,
                                      const std::wstring& content,
                                      const std::string& encoding) {
    QByteArray data;

    if (encoding == "UTF-8-BOM") {
        data.append((char)0xEF);
        data.append((char)0xBB);
        data.append((char)0xBF);
        std::string utf8 = WstringToUtf8(content);
        data.append(utf8.data(), (int)utf8.size());
    } else if (encoding == "UTF-8") {
        std::string utf8 = WstringToUtf8(content);
        data.append(utf8.data(), (int)utf8.size());
    } else if (encoding == "CP1251") {
        int size_needed = WideCharToMultiByte(1251, 0, content.data(),
                                              (int)content.size(), nullptr, 0, nullptr, nullptr);
        std::string strTo(size_needed, 0);
        WideCharToMultiByte(1251, 0, content.data(), (int)content.size(),
                            &strTo[0], size_needed, nullptr, nullptr);
        data.append(strTo.data(), (int)strTo.size());
    }

    QFile file(QString::fromStdWString(path));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    file.write(data);
    file.close();
    return true;
}

int CoreLogic::SmartReplace(std::wstring& text,
                            const std::wstring& searchBmp,
                            const std::wstring& replaceSvg) {
    int count = 0;
    size_t pos = 0;

    while ((pos = text.find(searchBmp, pos)) != std::wstring::npos) {
        bool leftBoundary = true;
        bool rightBoundary = true;

        if (pos > 0) {
            wchar_t leftChar = text[pos - 1];
            if (iswalnum(leftChar) || leftChar == L'_' || leftChar == L'.') {
                leftBoundary = false;
            }
        }

        size_t endPos = pos + searchBmp.length();
        if (endPos < text.length()) {
            wchar_t rightChar = text[endPos];
            if (iswalnum(rightChar) || rightChar == L'_') {
                rightBoundary = false;
            }
        }

        if (leftBoundary && rightBoundary) {
            text.replace(pos, searchBmp.length(), replaceSvg);
            pos += replaceSvg.length();
            count++;
        } else {
            pos += searchBmp.length();
        }
    }
    return count;
}

std::vector<TextReplaceResult> CoreLogic::UpdateTextFiles(
    const std::wstring& rootDir,
    bool recursive,
    const std::vector<std::pair<std::wstring, std::wstring>>& bmpToSvgMap,
    const std::vector<std::wstring>& extensions,
    std::atomic<bool>& stopFlag)
{
    std::vector<TextReplaceResult> results;
    if (!fs::exists(rootDir) || !fs::is_directory(rootDir)) return results;

    auto processFile = [&](const fs::path& filePath) {
        if (stopFlag.load()) return;

        std::error_code ec;
        auto fileSize = fs::file_size(filePath, ec);
        if (!ec && fileSize > 50 * 1024 * 1024) {
            results.push_back({filePath.wstring(), 0, false, L"Файл слишком большой (>50 МБ). Пропущен."});
            return;
        }

        TextReplaceResult res;
        res.filePath = filePath.wstring();

        std::string encoding;
        std::wstring content = ReadFileWithEncoding(res.filePath, encoding);

        if (content.empty() && fs::file_size(filePath) > 0) {
            res.errorMessage = L"Не удалось прочитать файл или файл пуст.";
            results.push_back(res);
            return;
        }

        bool changed = false;
        for (const auto& pair : bmpToSvgMap) {
            int replaced = SmartReplace(content, pair.first, pair.second);
            if (replaced > 0) {
                res.replacementsCount += replaced;
                changed = true;
            }
        }

        if (changed) {
            if (WriteFileWithEncoding(res.filePath, content, encoding)) {
                res.success = true;
            } else {
                res.errorMessage = L"Ошибка при записи файла.";
            }
        } else {
            res.success = true;
        }
        results.push_back(res);
    };

    // Нормализуем расширения текстовых файлов
    std::vector<std::wstring> normExts;
    for (auto e : extensions) {
        if (e.empty()) continue;
        if (e[0] != L'.') e = L"." + e;
        normExts.push_back(ToLowerW(e));
    }

    auto checkEntry = [&](const fs::directory_entry& entry) {
        if (!entry.is_regular_file()) return;
        std::wstring ext = ToLowerW(entry.path().extension().wstring());
        if (std::find(normExts.begin(), normExts.end(), ext) != normExts.end()) {
            processFile(entry.path());
        }
    };

    if (recursive) {
        for (const auto& entry : fs::recursive_directory_iterator(rootDir)) {
            if (stopFlag.load()) break;
            checkEntry(entry);
        }
    } else {
        for (const auto& entry : fs::directory_iterator(rootDir)) {
            if (stopFlag.load()) break;
            checkEntry(entry);
        }
    }

    return results;
}