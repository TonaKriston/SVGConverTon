#pragma once
#include <string>
#include <vector>

class Vectorizer {
public:
    // Конвертация одного BMP файла в SVG. 
    // Возвращает true в случае успеха, false при ошибке. 
    // В outError записывается текст ошибки, если что-то пошло не так.
    static bool ConvertBmpToSvg(const std::wstring& bmpPath, const std::wstring& svgPath, std::wstring& outError);
};