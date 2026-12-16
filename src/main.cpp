#include <QApplication>
#include <QStyleFactory>
#include <clocale>
#include "GUI.h"

int main(int argc, char *argv[]) {
    setlocale(LC_ALL, "");

    // Инициализация приложения Qt
    QApplication app(argc, argv);

    // (Опционально) Установка более современного стиля интерфейса "Fusion"
    // Помогает избежать старомодного вида Windows 98 при использовании стандартных виджетов
    app.setStyle(QStyleFactory::create("Fusion"));

    // Создаем и показываем главное окно
    MainWindow mainWindow;
    mainWindow.show();

    // Запускаем цикл событий Qt
    return app.exec();
}