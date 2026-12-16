#include "Vectorizer.h"
#include <neroued/vectorizer/vectorizer.h>
#include <neroued/vectorizer/logging.h>
#include <filesystem>
#include <iostream>
#include <fstream>

// Пространство имен библиотеки (согласно документации)
namespace nv = neroued::vectorizer;
namespace fs = std::filesystem;

bool Vectorizer::ConvertBmpToSvg(const std::wstring& bmpPath, const std::wstring& svgPath, std::wstring& outError) {
    try {
        // 1. Настройка логгера (отключаем лишний шум, оставляем только предупреждения и ошибки)
        nv::SetLogLevel(nv::LogLevel::Warn);

        // 2. Создаем конфигурацию.
        // Для конвертации обычных картинок (фото, скан, логотип) лучше всего использовать Auto 
        // или соответствующий пресет. В данном случае берем Auto, он сам подберет метод (Abetting/Overlapping).
        auto cfg = nv::VectorizerConfig::FromPreset(nv::TracePreset::Auto);

        // 3. Конвертация. Библиотека принимает std::filesystem::path напрямую
        auto res = nv::Vectorize(fs::path(bmpPath), cfg);

        // 4. Проверка на ошибки (если вектор пустой или библиотека вернула ошибку)
        if (res.svg.empty()) {
            outError = L"Библиотека вернула пустой SVG. Возможно, изображение повреждено.";
            return false;
        }

        // 5. Сохранение файла
// В C++ API нет метода save(), поэтому записываем поле res.svg напрямую
std::ofstream svgFile(fs::path(svgPath), std::ios::binary);
if (svgFile.is_open()) {
    svgFile << res.svg;
    svgFile.close();
} else {
    outError = L"Не удалось открыть файл для записи SVG.";
    return false;
}

        // 6. Дополнительная валидация: убеждаемся, что файл реально создан
        if (!fs::exists(svgPath) || fs::file_size(svgPath) == 0) {
            outError = L"SVG файл создан, но имеет размер 0 байт.";
            return false;
        }

        return true;

    } catch (const std::exception& e) {
        // Ловим исключения от OpenCV или самого vectorizer
        // Переводим std::string в std::wstring для нашего интерфейса
        std::string err(e.what());
        outError = std::wstring(err.begin(), err.end());
        return false;
    } catch (...) {
        outError = L"Неизвестная ошибка при работе библиотеки векторизации.";
        return false;
    }
}