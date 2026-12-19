#pragma once
#include <string>
#include <vector>
#include <functional>
#include <atomic>

struct TextReplaceResult {
    std::wstring filePath;
    int replacementsCount = 0;
    bool success = false;
    std::wstring errorMessage;
};

class CoreLogic {
public:
    // Поиск файлов изображений с заданными расширениями (например, {L".bmp", L".png"})
    static std::vector<std::wstring> FindImageFiles(const std::wstring& rootDir,
                                                    bool recursive,
                                                    const std::vector<std::wstring>& extensions);

    // Безопасное удаление исходного изображения
    static bool SafeDeleteOriginal(const std::wstring& srcPath,
                                   const std::wstring& svgPath,
                                   std::wstring& outError);

    // Обновление ссылок в текстовых файлах.
    // bmpToSvgMap: ключ — старое имя (например, "Logo.BMP" или "pic.png"),
    //              значение — новое имя ("Logo.svg" / "pic.svg")
    static std::vector<TextReplaceResult> UpdateTextFiles(
        const std::wstring& rootDir,
        bool recursive,
        const std::vector<std::pair<std::wstring, std::wstring>>& bmpToSvgMap,
        const std::vector<std::wstring>& extensions,
        std::atomic<bool>& stopFlag
    );

private:
    static std::wstring ReadFileWithEncoding(const std::wstring& path, std::string& outEncoding);
    static bool WriteFileWithEncoding(const std::wstring& path,
                                      const std::wstring& content,
                                      const std::string& encoding);
    static int SmartReplace(std::wstring& text,
                            const std::wstring& searchBmp,
                            const std::wstring& replaceSvg);
};