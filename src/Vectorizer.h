#pragma once
#include <string>

class Vectorizer {
public:
    // Конвертация изображения (BMP/PNG/JPG/JPEG) в SVG.
    static bool ConvertImageToSvg(const std::wstring& imagePath,
                                  const std::wstring& svgPath,
                                  std::wstring& outError);
};