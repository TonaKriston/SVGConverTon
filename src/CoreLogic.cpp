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
    // --- Чтение через QFile (корректно работает с кириллицей в путях на Windows) ---
    QFile file(QString::fromStdWString(path));
    if (!file.open(QIODevice::ReadOnly)) return L"";

    QByteArray data = file.readAll();
    file.close();

    std::string content(data.constData(), data.size());
    if (content.empty()) return L"";

    // --- Проверка BOM (UTF-8-BOM) ---
    if (content.size() >= 3 &&
        (unsigned char)content[0] == 0xEF &&
        (unsigned char)content[1] == 0xBB &&
        (unsigned char)content[2] == 0xBF) {
        outEncoding = "UTF-8-BOM";
        std::string body = content.substr(3);   // убираем BOM
        return Utf8ToWstring(body);
    }

    // --- Надёжная проверка: валиден ли файл как UTF-8 ---
    int check = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                    content.data(), (int)content.size(), nullptr, 0);
    if (check > 0) {
        outEncoding = "UTF-8";
        return Utf8ToWstring(content);
    }

    // --- Иначе считаем, что это Windows-1251 ---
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