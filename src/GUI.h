#pragma once

#include <QMainWindow>
#include <QThread>
#include <QString>
#include <vector>
#include <atomic>
#include <QDialog>
#include <QStringList>

// Предварительное объявление классов Qt (чтобы не тянуть тяжелые заголовки в .h)
class QLineEdit;
class QCheckBox;
class QPushButton;
class QProgressBar;
class QTextEdit;
class QListWidget;

// =========================================================================
// Класс Worker: выполняется в отдельном потоке, чтобы не вешать интерфейс
// =========================================================================
class Worker : public QObject {
    Q_OBJECT
public:
    Worker(QObject* parent = nullptr) : QObject(parent), stopRequested(false) {}

public slots:
    // Основной метод, который запускается в фоне
    void process(const QString& folderPath, 
                 bool recursive, 
                 bool deleteOriginals, 
                 bool updateTexts,
                 const QStringList& textExtensions);

    // Слот для безопасной отмены
    void requestStop() { stopRequested = true; }

signals:
    // Сигналы для обновления GUI (передаются в главный поток)
    void logMessage(const QString& message);
    void progressUpdated(int current, int total);
    void finished();
    void errorOccurred(const QString& error);

private:
    std::atomic<bool> stopRequested;
};

// =========================================================================
// Класс MainWindow: сам графический интерфейс
// =========================================================================
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

protected:
    // Переопределяем события для поддержки Drag & Drop (перетаскивания папок)
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private slots:
    void selectFolder();
    void startProcessing();
    void cancelProcessing();
    void appendLog(const QString& text);
    void updateProgress(int current, int total);
    void onProcessFinished();
    void openSettings();

private:
    // Элементы интерфейса
    QLineEdit* pathEdit;
    QPushButton* browseBtn;
    
    QCheckBox* recursiveCheck;
    QCheckBox* deleteBmpCheck;
    QCheckBox* updateTextsCheck;
    
    QPushButton* startBtn;
    QPushButton* cancelBtn;
    QProgressBar* progressBar;
    QTextEdit* logWindow;
    QPushButton* settingsBtn;          // кнопка «Настройки»
    QStringList selectedExtensions;    // выбранные пользователем расширения
    void loadSettings();
    void saveSettings();

    // Поток и рабочий объект
    QThread* workerThread;
    Worker* worker;

    void setupUI();
    void setControlsEnabled(bool enabled);
};

// =========================================================================
// Диалог настройки расширений текстовых файлов
// =========================================================================
class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(const QStringList& currentExtensions, QWidget* parent = nullptr);
    QStringList getSelectedExtensions() const;

private slots:
    void selectAll();
    void clearAll();

private:
    QListWidget* extList;
    QPushButton* okBtn;
    QPushButton* cancelBtn;
    QPushButton* selectAllBtn;
    QPushButton* clearAllBtn;

    // Базовый список расширений, которые предлагаем пользователю
    static const QStringList defaultExtensions;
};