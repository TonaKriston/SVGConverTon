#include "CoreLogic.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <windows.h>

namespace fs = std::filesystem;

// Вспомогательная функция для конвертации std::string (UTF-8) в std::wstring
std::wstring Utf8ToWstring(const std::string& str) {
    if (str.empty()) return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

// Вспомогательная функция для конвертации std::wstring в std::string (UTF-8)
std::string WstringToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

std::vector<std::wstring> CoreLogic::FindBmpFiles(const std::wstring& rootDir, bool recursive) {
    std::vector<std::wstring> result;
    if (!fs::exists(rootDir) || !fs::is_directory(rootDir)) return result;

    if (recursive) {
        for (const auto& entry : fs::recursive_directory_iterator(rootDir)) {
            if (entry.is_regular_file()) {
                std::wstring ext = entry.path().extension().wstring();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
                if (ext == L".bmp") {
                    result.push_back(entry.path().wstring());
                }
            }
        }
    } else {
        for (const auto& entry : fs::directory_iterator(rootDir)) {
            if (entry.is_regular_file()) {
                std::wstring ext = entry.path().extension().wstring();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
                if (ext == L".bmp") {
                    result.push_back(entry.path().wstring());
                }
            }
        }
    }
    return result;
}

bool CoreLogic::SafeDeleteOriginal(const std::wstring& bmpPath, const std::wstring& svgPath, std::wstring& outError) {
    // Условие безопасности: проверяем, что SVG создан и его размер > 0
    if (!fs::exists(svgPath)) {
        outError = L"SVG файл не был создан.";
        return false;
    }
    if (fs::file_size(svgPath) == 0) {
        outError = L"SVG файл имеет размер 0 байт.";
        return false;
    }

    // Пытаемся удалить исходник
    std::error_code ec;
    if (!fs::remove(bmpPath, ec)) {
        outError = L"Ошибка при удалении файла: " + std::wstring(ec.message().begin(), ec.message().end());
        return false;
    }
    return true;
}

// Чтение файла с автоопределением кодировки (UTF-8 BOM, UTF-8, ANSI/Windows-1251)
std::wstring CoreLogic::ReadFileWithEncoding(const std::wstring& path, std::string& outEncoding) {
    // ИСПРАВЛЕНИЕ: оборачиваем в std::filesystem::path для совместимости с g++
    std::ifstream file(fs::path(path), std::ios::binary);
    if (!file) return L"";

    // Читаем первые 3 байта для проверки BOM
    char bom[3];
    file.read(bom, 3);
    if (file.gcount() == 3 && (unsigned char)bom[0] == 0xEF && (unsigned char)bom[1] == 0xBB && (unsigned char)bom[2] == 0xBF) {
        outEncoding = "UTF-8-BOM";
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        return Utf8ToWstring(content);
    }
    else {
        file.seekg(0, std::ios::beg);
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        
        // Простая эвристика: если есть нулевые байты (что-то не так) или пытаемся декодировать как UTF-8
        bool isUtf8 = true;
        for (size_t i = 0; i < content.size(); ++i) {
            if ((unsigned char)content[i] > 127) {
                // Если байт не является частью UTF-8 последовательности
                if ((unsigned char)content[i] < 0xC0) { isUtf8 = false; break; }
            }
        }

        if (isUtf8) {
            outEncoding = "UTF-8";
            return Utf8ToWstring(content);
        } else {
            // Считаем, что это Windows-1251
            outEncoding = "CP1251";
            int size_needed = MultiByteToWideChar(1251, 0, &content[0], (int)content.size(), NULL, 0);
            std::wstring wstrTo(size_needed, 0);
            MultiByteToWideChar(1251, 0, &content[0], (int)content.size(), &wstrTo[0], size_needed);
            return wstrTo;
        }
    }
}

bool CoreLogic::WriteFileWithEncoding(const std::wstring& path, const std::wstring& content, const std::string& encoding) {
    //оборачиваем в std::filesystem::path для совместимости с g++
    std::ofstream file(fs::path(path), std::ios::binary);
    if (!file) return false;

    if (encoding == "UTF-8-BOM") {
        char bom[3] = { (char)0xEF, (char)0xBB, (char)0xBF };
        file.write(bom, 3);
        file << WstringToUtf8(content);
    } else if (encoding == "UTF-8") {
        file << WstringToUtf8(content);
    } else if (encoding == "CP1251") {
        int size_needed = WideCharToMultiByte(1251, 0, &content[0], (int)content.size(), NULL, 0, NULL, NULL);
        std::string strTo(size_needed, 0);
        WideCharToMultiByte(1251, 0, &content[0], (int)content.size(), &strTo[0], size_needed, NULL, NULL);
        file << strTo;
    }
    return true;
}

// Умная замена с защитой от частичных совпадений (например, cat.bmp не заменит my_cat.bmp)
int CoreLogic::SmartReplace(std::wstring& text, const std::wstring& searchBmp, const std::wstring& replaceSvg) {
    int count = 0;
    size_t pos = 0;
    
    // Ищем вхождения
    while ((pos = text.find(searchBmp, pos)) != std::wstring::npos) {
        bool leftBoundary = true;
        bool rightBoundary = true;

        // Проверяем символ слева. Он не должен быть буквой, цифрой, точкой или подчеркиванием
        if (pos > 0) {
            wchar_t leftChar = text[pos - 1];
            if (iswalnum(leftChar) || leftChar == L'_' || leftChar == L'.') {
                leftBoundary = false;
            }
        }

        // Проверяем символ справа
        size_t endPos = pos + searchBmp.length();
        if (endPos < text.length()) {
            wchar_t rightChar = text[endPos];
            // Если следующий символ - буква или цифра, это часть другого слова
            if (iswalnum(rightChar) || rightChar == L'_') {
                rightBoundary = false;
            }
        }

        if (leftBoundary && rightBoundary) {
            text.replace(pos, searchBmp.length(), replaceSvg);
            pos += replaceSvg.length(); // Сдвигаем позицию вперед
            count++;
        } else {
            pos += searchBmp.length(); // Если не подошло, ищем дальше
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
        if (stopFlag.load()) return; // Проверка на отмену

        // Проверка размера (пропускаем файлы > 50 МБ)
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
            // Ищем как полное имя файла (с учетом регистра)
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
            res.success = true; // Файл прочитан, но замен не было
        }
        results.push_back(res);
    };

    if (recursive) {
        for (const auto& entry : fs::recursive_directory_iterator(rootDir)) {
            if (stopFlag.load()) break;
            if (entry.is_regular_file()) {
                std::wstring ext = entry.path().extension().wstring();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
                if (std::find(extensions.begin(), extensions.end(), ext) != extensions.end()) {
                    processFile(entry.path());
                }
            }
        }
    } else {
        for (const auto& entry : fs::directory_iterator(rootDir)) {
            if (stopFlag.load()) break;
            if (entry.is_regular_file()) {
                std::wstring ext = entry.path().extension().wstring();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
                if (std::find(extensions.begin(), extensions.end(), ext) != extensions.end()) {
                    processFile(entry.path());
                }
            }
        }
    }

    return results;
}