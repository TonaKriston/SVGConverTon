#pragma once

#include <QMainWindow>
#include <QThread>
#include <QString>
#include <vector>
#include <atomic>
#include <QDialog>
#include <QStringList>

class QLineEdit;
class QCheckBox;
class QPushButton;
class QProgressBar;
class QTextEdit;
class QListWidget;

class Worker : public QObject {
    Q_OBJECT
public:
    Worker(QObject* parent = nullptr) : QObject(parent), stopRequested(false) {}

public slots:
    void process(const QString& folderPath,
                 bool recursive,
                 bool deleteOriginals,
                 bool updateTexts,
                 const QStringList& textExtensions,
                 const QStringList& imageExtensions);

    void requestStop() { stopRequested = true; }

signals:
    void logMessage(const QString& message);
    void progressUpdated(int current, int total);
    void finished();
    void errorOccurred(const QString& error);

private:
    std::atomic<bool> stopRequested;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

protected:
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
    void openImageSettings();

private:
    QLineEdit* pathEdit;
    QPushButton* browseBtn;

    QCheckBox* recursiveCheck;
    QCheckBox* deleteBmpCheck;
    QCheckBox* updateTextsCheck;

    QPushButton* startBtn;
    QPushButton* cancelBtn;
    QProgressBar* progressBar;
    QTextEdit* logWindow;
    QPushButton* settingsBtn;       // настройки текстовых расширений
    QPushButton* imageSettingsBtn;  // настройки расширений изображений

    QStringList selectedExtensions;       // текстовые расширения
    QStringList selectedImageExtensions;  // расширения изображений

    void loadSettings();
    void saveSettings();

    QThread* workerThread;
    Worker* worker;

    void setupUI();
    void setControlsEnabled(bool enabled);
};

// Диалог настройки расширений текстовых файлов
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

    static const QStringList defaultExtensions;
};

// Диалог настройки расширений изображений (BMP/PNG/JPG/JPEG)
class ImageSettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit ImageSettingsDialog(const QStringList& currentExtensions, QWidget* parent = nullptr);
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

    static const QStringList defaultExtensions;
};