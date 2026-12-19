#include "GUI.h"
#include "Vectorizer.h"
#include "CoreLogic.h"

#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QProgressBar>
#include <QTextEdit>
#include <QFileDialog>
#include <QMessageBox>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QDir>
#include <QDateTime>
#include <QApplication>
#include <QScrollBar>
#include <QFileInfo>
#include <QDialogButtonBox>
#include <QListWidget>
#include <QSettings>
#include <QInputDialog>
#include <QFile>

// ============ SettingsDialog (текстовые расширения) ============

const QStringList SettingsDialog::defaultExtensions = {
    ".txt", ".html", ".css", ".js", ".json",
    ".xml", ".md", ".csv", ".yaml", ".ini",
    ".htm", ".cpp", ".h", ".py", ".log"
};

SettingsDialog::SettingsDialog(const QStringList& currentExtensions, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle("Настройка расширений текстовых файлов");
    resize(350, 420);

    QVBoxLayout* layout = new QVBoxLayout(this);

    QLabel* label = new QLabel("Отметьте расширения, в которых нужно обновлять ссылки:");
    layout->addWidget(label);

    extList = new QListWidget(this);
    QStringList allExtensions = defaultExtensions;
    for (const QString& ext : currentExtensions) {
        if (!allExtensions.contains(ext)) allExtensions.append(ext);
    }

    for (const QString& ext : allExtensions) {
        QListWidgetItem* item = new QListWidgetItem(ext, extList);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(currentExtensions.contains(ext) ? Qt::Checked : Qt::Unchecked);
    }
    layout->addWidget(extList);

    QHBoxLayout* bulkLayout = new QHBoxLayout();
    selectAllBtn = new QPushButton("Выбрать все");
    clearAllBtn = new QPushButton("Снять все");
    bulkLayout->addWidget(selectAllBtn);
    bulkLayout->addWidget(clearAllBtn);
    layout->addLayout(bulkLayout);

    QHBoxLayout* btnLayout = new QHBoxLayout();
    okBtn = new QPushButton("OK");
    cancelBtn = new QPushButton("Отмена");
    btnLayout->addStretch();
    btnLayout->addWidget(okBtn);
    btnLayout->addWidget(cancelBtn);
    layout->addLayout(btnLayout);

    connect(selectAllBtn, &QPushButton::clicked, this, &SettingsDialog::selectAll);
    connect(clearAllBtn, &QPushButton::clicked, this, &SettingsDialog::clearAll);
    connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void SettingsDialog::selectAll() {
    for (int i = 0; i < extList->count(); ++i)
        extList->item(i)->setCheckState(Qt::Checked);
}

void SettingsDialog::clearAll() {
    for (int i = 0; i < extList->count(); ++i)
        extList->item(i)->setCheckState(Qt::Unchecked);
}

QStringList SettingsDialog::getSelectedExtensions() const {
    QStringList result;
    for (int i = 0; i < extList->count(); ++i) {
        QListWidgetItem* item = extList->item(i);
        if (item->checkState() == Qt::Checked)
            result.append(item->text());
    }
    return result;
}

// ============ ImageSettingsDialog (расширения изображений) ============

const QStringList ImageSettingsDialog::defaultExtensions = {
    ".bmp", ".png", ".jpg", ".jpeg"
};

ImageSettingsDialog::ImageSettingsDialog(const QStringList& currentExtensions, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle("Настройка расширений изображений");
    resize(320, 300);

    QVBoxLayout* layout = new QVBoxLayout(this);

    QLabel* label = new QLabel("Отметьте расширения изображений, которые нужно конвертировать:");
    layout->addWidget(label);

    extList = new QListWidget(this);
    QStringList allExtensions = defaultExtensions;
    for (const QString& ext : currentExtensions) {
        if (!allExtensions.contains(ext)) allExtensions.append(ext);
    }

    for (const QString& ext : allExtensions) {
        QListWidgetItem* item = new QListWidgetItem(ext, extList);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(currentExtensions.contains(ext) ? Qt::Checked : Qt::Unchecked);
    }
    layout->addWidget(extList);

    QHBoxLayout* bulkLayout = new QHBoxLayout();
    selectAllBtn = new QPushButton("Выбрать все");
    clearAllBtn = new QPushButton("Снять все");
    bulkLayout->addWidget(selectAllBtn);
    bulkLayout->addWidget(clearAllBtn);
    layout->addLayout(bulkLayout);

    QHBoxLayout* btnLayout = new QHBoxLayout();
    okBtn = new QPushButton("OK");
    cancelBtn = new QPushButton("Отмена");
    btnLayout->addStretch();
    btnLayout->addWidget(okBtn);
    btnLayout->addWidget(cancelBtn);
    layout->addLayout(btnLayout);

    connect(selectAllBtn, &QPushButton::clicked, this, &ImageSettingsDialog::selectAll);
    connect(clearAllBtn, &QPushButton::clicked, this, &ImageSettingsDialog::clearAll);
    connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void ImageSettingsDialog::selectAll() {
    for (int i = 0; i < extList->count(); ++i)
        extList->item(i)->setCheckState(Qt::Checked);
}

void ImageSettingsDialog::clearAll() {
    for (int i = 0; i < extList->count(); ++i)
        extList->item(i)->setCheckState(Qt::Unchecked);
}

QStringList ImageSettingsDialog::getSelectedExtensions() const {
    QStringList result;
    for (int i = 0; i < extList->count(); ++i) {
        QListWidgetItem* item = extList->item(i);
        if (item->checkState() == Qt::Checked)
            result.append(item->text());
    }
    return result;
}

// =========================================================================
// Worker
// =========================================================================
void Worker::process(const QString& folderPath,
                     bool recursive,
                     bool deleteOriginals,
                     bool updateTexts,
                     const QStringList& textExtensions,
                     const QStringList& imageExtensions)
{
    stopRequested = false;
    QString stdFolderPath = QDir::toNativeSeparators(folderPath);
    std::wstring rootDir = stdFolderPath.toStdWString();

    emit logMessage(QString("[%1] === Запуск обработки ===")
                    .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));

    // Преобразуем список расширений изображений в std::vector<std::wstring>
    std::vector<std::wstring> imgExts;
    for (const QString& ext : imageExtensions) {
        imgExts.push_back(ext.toStdWString());
    }

    emit logMessage("Поиск файлов изображений...");

    // 1. Поиск изображений
    auto imageFiles = CoreLogic::FindImageFiles(rootDir, recursive, imgExts);

    if (stopRequested) {
        emit logMessage("Операция отменена пользователем.");
        emit finished();
        return;
    }

    if (imageFiles.empty()) {
        emit logMessage("Файлы изображений не найдены.");
        emit finished();
        return;
    }

    emit logMessage(QString("Найдено файлов изображений: %1").arg(imageFiles.size()));
    emit progressUpdated(0, (int)imageFiles.size());

    // Словарь для замены в текстах: { "image.png", "image.svg" }
    std::vector<std::pair<std::wstring, std::wstring>> replaceMap;

    // 2. Пакетная векторизация
    int successCount = 0;
    for (size_t i = 0; i < imageFiles.size(); ++i) {
        if (stopRequested) {
            emit logMessage("Процесс прерван пользователем на этапе конвертации.");
            break;
        }

        const std::wstring& imgPath = imageFiles[i];
        // Заменяем последнее расширение на .svg
        size_t dotPos = imgPath.find_last_of(L'.');
        std::wstring svgPath = imgPath;
        if (dotPos != std::wstring::npos) {
            svgPath.replace(dotPos, std::wstring::npos, L".svg");
        } else {
            svgPath += L".svg";
        }

        QString qImgPath = QString::fromStdWString(imgPath);
        emit logMessage(QString("Конвертация: %1").arg(QFileInfo(qImgPath).fileName()));

        std::wstring error;
        if (Vectorizer::ConvertImageToSvg(imgPath, svgPath, error)) {
            successCount++;

            // Запоминаем для замены текста (имя файла с расширением)
            std::wstring imgName = QFileInfo(qImgPath).fileName().toStdWString();
            std::wstring svgName = imgName;
            size_t dotPos2 = svgName.find_last_of(L'.');
            if (dotPos2 != std::wstring::npos) {
                svgName.replace(dotPos2, std::wstring::npos, L".svg");
            } else {
                svgName += L".svg";
            }
            replaceMap.push_back({imgName, svgName});

            if (deleteOriginals) {
                std::wstring delError;
                if (CoreLogic::SafeDeleteOriginal(imgPath, svgPath, delError)) {
                    emit logMessage("  -> Успешно. Исходник удален.");
                } else {
                    emit logMessage(QString("  -> SVG создан, но исходник не удален: %1")
                                    .arg(QString::fromStdWString(delError)));
                }
            } else {
                emit logMessage("  -> Успешно.");
            }
        } else {
            emit logMessage(QString("  -> ОШИБКА: %1")
                            .arg(QString::fromStdWString(error)));
        }

        emit progressUpdated((int)i + 1, (int)imageFiles.size());
    }

    // 3. Обновление ссылок в текстовых файлах
    if (updateTexts && !stopRequested && !replaceMap.empty()) {
        emit logMessage("=== Начало сканирования текстовых файлов ===");

        std::vector<std::wstring> exts;
        for (const QString& ext : textExtensions) {
            exts.push_back(ext.toStdWString());
        }

        auto textResults = CoreLogic::UpdateTextFiles(rootDir, recursive, replaceMap, exts, stopRequested);

        int modifiedFiles = 0;
        for (const auto& res : textResults) {
            if (!res.errorMessage.empty()) {
                emit logMessage(QString("Ошибка в файле %1: %2")
                    .arg(QString::fromStdWString(res.filePath))
                    .arg(QString::fromStdWString(res.errorMessage)));
            } else if (res.replacementsCount > 0) {
                modifiedFiles++;
                emit logMessage(QString("Изменен: %1 (замен: %2)")
                    .arg(QFileInfo(QString::fromStdWString(res.filePath)).fileName())
                    .arg(res.replacementsCount));
            }
        }
        emit logMessage(QString("Обработано текстовых файлов. Изменено: %1").arg(modifiedFiles));
    }

    emit logMessage(QString("=== Завершено. Успешно сконвертировано: %1 из %2 ===")
                    .arg(successCount).arg(imageFiles.size()));
    emit finished();
}

// =========================================================================
// MainWindow
// =========================================================================

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("SVG ConverTon - Пакетная векторизация");
    resize(700, 600);
    setAcceptDrops(true);

    loadSettings();
    setupUI();

    workerThread = new QThread(this);
    worker = new Worker();
    worker->moveToThread(workerThread);

    connect(workerThread, &QThread::finished, worker, &QObject::deleteLater);
    connect(worker, &Worker::logMessage, this, &MainWindow::appendLog);
    connect(worker, &Worker::progressUpdated, this, &MainWindow::updateProgress);
    connect(worker, &Worker::finished, this, &MainWindow::onProcessFinished);

    workerThread->start();
}

MainWindow::~MainWindow() {
    if (workerThread->isRunning()) {
        worker->requestStop();
        workerThread->quit();
        workerThread->wait();
    }
}

void MainWindow::setupUI() {
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);

    // 1. Выбор папки
    QHBoxLayout* pathLayout = new QHBoxLayout();
    pathEdit = new QLineEdit();
    pathEdit->setPlaceholderText("Выберите рабочую папку или перетащите её сюда...");
    browseBtn = new QPushButton("Обзор...");
    pathLayout->addWidget(pathEdit);
    pathLayout->addWidget(browseBtn);
    mainLayout->addLayout(pathLayout);

    // 2. Опции
    QFormLayout* optionsLayout = new QFormLayout();
    recursiveCheck = new QCheckBox("Искать во вложенных папках (рекурсивно)");
    deleteBmpCheck = new QCheckBox("Удалять исходные файлы после конвертации");
    updateTextsCheck = new QCheckBox("Обновить ссылки в текстовых файлах");
    updateTextsCheck->setChecked(true);

    optionsLayout->addRow(recursiveCheck);
    optionsLayout->addRow(deleteBmpCheck);
    optionsLayout->addRow(updateTextsCheck);

    // Кнопки настроек расширений
    QHBoxLayout* settingsLayout = new QHBoxLayout();
    settingsBtn = new QPushButton("Настройки текстовых расширений...");
    imageSettingsBtn = new QPushButton("Настройки расширений изображений...");
    settingsLayout->addWidget(settingsBtn);
    settingsLayout->addWidget(imageSettingsBtn);
    optionsLayout->addRow(settingsLayout);

    mainLayout->addLayout(optionsLayout);

    connect(settingsBtn, &QPushButton::clicked, this, &MainWindow::openSettings);
    connect(imageSettingsBtn, &QPushButton::clicked, this, &MainWindow::openImageSettings);

    // 3. Кнопки управления
    QHBoxLayout* btnLayout = new QHBoxLayout();
    startBtn = new QPushButton("Старт");
    startBtn->setMinimumHeight(40);
    startBtn->setStyleSheet("background-color: #4CAF50; color: white; font-weight: bold; font-size: 14px;");

    cancelBtn = new QPushButton("Отмена");
    cancelBtn->setMinimumHeight(40);
    cancelBtn->setEnabled(false);
    cancelBtn->setStyleSheet("background-color: #f44336; color: white; font-weight: bold; font-size: 14px;");

    btnLayout->addWidget(startBtn);
    btnLayout->addWidget(cancelBtn);
    mainLayout->addLayout(btnLayout);

    // 4. Прогресс-бар
    progressBar = new QProgressBar();
    progressBar->setValue(0);
    mainLayout->addWidget(progressBar);

    // 5. Лог-окно
    logWindow = new QTextEdit();
    logWindow->setReadOnly(true);
    logWindow->setFont(QFont("Consolas", 9));
    mainLayout->addWidget(logWindow);

    // Подключение слотов
    connect(browseBtn, &QPushButton::clicked, this, &MainWindow::selectFolder);
    connect(startBtn, &QPushButton::clicked, this, &MainWindow::startProcessing);
    connect(cancelBtn, &QPushButton::clicked, this, &MainWindow::cancelProcessing);
}

void MainWindow::selectFolder() {
    QString dir = QFileDialog::getExistingDirectory(this, "Выберите папку для обработки", pathEdit->text());
    if (!dir.isEmpty()) {
        pathEdit->setText(dir);
    }
}

void MainWindow::startProcessing() {
    QString path = pathEdit->text();
    if (path.isEmpty() || !QDir(path).exists()) {
        QMessageBox::warning(this, "Ошибка", "Выберите корректную рабочую папку.");
        return;
    }

    if (selectedImageExtensions.isEmpty()) {
        QMessageBox::warning(this, "Ошибка",
            "Не выбрано ни одного расширения изображений. Откройте «Настройки расширений изображений...».");
        return;
    }

    if (updateTextsCheck->isChecked() && selectedExtensions.isEmpty()) {
        QMessageBox::warning(this, "Ошибка",
            "Не выбрано ни одного расширения текстовых файлов. Откройте «Настройки расширений...».");
        return;
    }

    setControlsEnabled(false);
    logWindow->clear();
    progressBar->setValue(0);

    QMetaObject::invokeMethod(worker, "process", Qt::QueuedConnection,
        Q_ARG(QString, path),
        Q_ARG(bool, recursiveCheck->isChecked()),
        Q_ARG(bool, deleteBmpCheck->isChecked()),
        Q_ARG(bool, updateTextsCheck->isChecked()),
        Q_ARG(QStringList, selectedExtensions),
        Q_ARG(QStringList, selectedImageExtensions)
    );
}

void MainWindow::cancelProcessing() {
    appendLog("Запрошена отмена операции...");
    worker->requestStop();
    cancelBtn->setEnabled(false);
}

void MainWindow::appendLog(const QString& text) {
    logWindow->append(text);
    logWindow->verticalScrollBar()->setValue(logWindow->verticalScrollBar()->maximum());
}

void MainWindow::updateProgress(int current, int total) {
    progressBar->setMaximum(total);
    progressBar->setValue(current);
}

void MainWindow::onProcessFinished() {
    setControlsEnabled(true);
    QMessageBox::information(this, "Готово", "Обработка файлов завершена.");
}

void MainWindow::setControlsEnabled(bool enabled) {
    startBtn->setEnabled(enabled);
    browseBtn->setEnabled(enabled);
    recursiveCheck->setEnabled(enabled);
    deleteBmpCheck->setEnabled(enabled);
    updateTextsCheck->setEnabled(enabled);
    cancelBtn->setEnabled(!enabled);
    settingsBtn->setEnabled(enabled);
    imageSettingsBtn->setEnabled(enabled);
}

void MainWindow::loadSettings() {
    QSettings settings("SVGConverTon", "Settings");
    selectedExtensions = settings.value("textExtensions").toStringList();

    if (selectedExtensions.isEmpty()) {
        selectedExtensions = {".txt", ".html", ".css", ".js", ".json",
                              ".xml", ".md", ".csv", ".yaml", ".ini"};
    }

    selectedImageExtensions = settings.value("imageExtensions").toStringList();
    if (selectedImageExtensions.isEmpty()) {
        selectedImageExtensions = {".bmp", ".png", ".jpg", ".jpeg"};
    }
}

void MainWindow::saveSettings() {
    QSettings settings("SVGConverTon", "Settings");
    settings.setValue("textExtensions", selectedExtensions);
    settings.setValue("imageExtensions", selectedImageExtensions);
}

void MainWindow::openSettings() {
    SettingsDialog dlg(selectedExtensions, this);
    if (dlg.exec() == QDialog::Accepted) {
        selectedExtensions = dlg.getSelectedExtensions();
        saveSettings();
        appendLog(QString("Настройки текстовых расширений сохранены. Выбрано: %1")
                  .arg(selectedExtensions.size()));
    }
}

void MainWindow::openImageSettings() {
    ImageSettingsDialog dlg(selectedImageExtensions, this);
    if (dlg.exec() == QDialog::Accepted) {
        selectedImageExtensions = dlg.getSelectedExtensions();
        saveSettings();
        appendLog(QString("Настройки расширений изображений сохранены. Выбрано: %1")
                  .arg(selectedImageExtensions.size()));
    }
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent* event) {
    const QMimeData* mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        QList<QUrl> urlList = mimeData->urls();
        QString path = urlList.at(0).toLocalFile();
        if (QDir(path).exists()) {
            pathEdit->setText(path);
        } else {
            QMessageBox::warning(this, "Ошибка", "Пожалуйста, перетащите папку, а не файл.");
        }
    }
}