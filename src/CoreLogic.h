#pragma once
#include <string>
#include <vector>
#include <functional>
#include <atomic>

// Структура для хранения результатов обработки текстового файла
struct TextReplaceResult {
    std::wstring filePath;
    int replacementsCount = 0;
    bool success = false;
    std::wstring errorMessage;
};

class CoreLogic {
public:
    // Функция для поиска всех .bmp файлов в директории (с учетом рекурсии)
    static std::vector<std::wstring> FindBmpFiles(const std::wstring& rootDir, bool recursive);

    // Функция для безопасного удаления исходного BMP
    // Возвращает true только если SVG существует, не поврежден и больше 0 байт
    static bool SafeDeleteOriginal(const std::wstring& bmpPath, const std::wstring& svgPath, std::wstring& outError);

    // Обновление ссылок в текстовых файлах. 
    // bmpToSvgMap: словарь, где ключ - старое имя (например, "Logo.BMP"), значение - новое ("Logo.svg")
    // extensions: список расширений для сканирования (например, {L".txt", L".html"})
    // stopFlag: атомарный флаг для безопасной отмены процесса
    static std::vector<TextReplaceResult> UpdateTextFiles(
        const std::wstring& rootDir,
        bool recursive,
        const std::vector<std::pair<std::wstring, std::wstring>>& bmpToSvgMap,
        const std::vector<std::wstring>& extensions,
        std::atomic<bool>& stopFlag
    );

private:
    // Вспомогательные функции для работы с кодировками
    static std::wstring ReadFileWithEncoding(const std::wstring& path, std::string& outEncoding);
    static bool WriteFileWithEncoding(const std::wstring& path, const std::wstring& content, const std::string& encoding);
    
    // Умная замена с учетом границ слов и путей
    static int SmartReplace(std::wstring& text, const std::wstring& searchBmp, const std::wstring& replaceSvg);
};