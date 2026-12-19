#include "Vectorizer.h"
#include <QFileInfo>
#include <neroued/vectorizer/vectorizer.h>
#include <neroued/vectorizer/logging.h>
#include <QFile>
#include <QString>
#include <QDir>
#include <QUuid>
#include <filesystem>

namespace nv = neroued::vectorizer;
namespace fs = std::filesystem;

bool Vectorizer::ConvertImageToSvg(const std::wstring& imagePath,
                                   const std::wstring& svgPath,
                                   std::wstring& outError) {
    try {
        nv::SetLogLevel(nv::LogLevel::Warn);
        auto cfg = nv::VectorizerConfig::FromPreset(nv::TracePreset::Auto);

        // 1. Копируем изображение во временный файл с ASCII-путём,
        //    сохраняя оригинальное расширение (библиотека определяет формат по содержимому/расширению).
        QString tempDir = QDir::tempPath();
        QString srcPathQ = QString::fromStdWString(imagePath);
        QString suffix = QFileInfo(srcPathQ).suffix(); // bmp / png / jpg / jpeg
        if (suffix.isEmpty()) suffix = "bmp";

        QString uniqueName = "svgconv_" + QUuid::createUuid().toString(QUuid::WithoutBraces)
                             + "." + suffix;
        QString tempImg = tempDir + "/" + uniqueName;

        QFile src(srcPathQ);
        if (!src.open(QIODevice::ReadOnly)) {
            outError = L"Не удалось открыть исходное изображение для копирования.";
            return false;
        }
        QFile dst(tempImg);
        if (!dst.open(QIODevice::WriteOnly)) {
            outError = L"Не удалось создать временный файл изображения.";
            return false;
        }
        QByteArray bytes = src.readAll();
        dst.write(bytes);
        src.close();
        dst.close();

        // 2. Вызываем Vectorize с чистым ASCII-путём
        auto res = nv::Vectorize(fs::path(tempImg.toStdWString()), cfg);

        // 3. Удаляем временный файл
        QFile::remove(tempImg);

        // 4. Проверка результата
        if (res.svg.empty()) {
            outError = L"Библиотека вернула пустой SVG. Возможно, изображение повреждено.";
            return false;
        }

        // 5. Сохраняем SVG по оригинальному (кириллическому) пути через QFile
        QFile svgFile(QString::fromStdWString(svgPath));
        if (!svgFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            outError = L"Не удалось открыть файл для записи SVG.";
            return false;
        }
        svgFile.write(res.svg.data(), (qint64)res.svg.size());
        svgFile.close();

        // 6. Валидация
        if (!svgFile.exists() || svgFile.size() == 0) {
            outError = L"SVG файл создан, но имеет размер 0 байт.";
            return false;
        }

        return true;

    } catch (const std::exception& e) {
        std::string err(e.what());
        outError = std::wstring(err.begin(), err.end());
        return false;
    } catch (...) {
        outError = L"Неизвестная ошибка при работе библиотеки векторизации.";
        return false;
    }
}