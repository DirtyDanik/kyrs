#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "logindialog.h"
#include <QInputDialog>
#include <QFileDialog>
#include <QMessageBox>
#include <QDebug>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QSplitter>
#include <QFileInfo>
#include <QDir>
#include <QPixmap>
#include <QIcon>
#include <QFile>
#include <QDialog>
#include <QScrollArea>
#include <QLineEdit>
#include <QApplication>
#include "timelinedialog.h"
#include "searchdialog.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_currentAlbum(nullptr)
{
    ui->setupUi(this);
    m_previewLabel = nullptr;
    m_infoLabel = nullptr;
    setupUI();

    loadThemeFromFile();
    showLoginDialog();

    // ПЫТАЕМСЯ ЗАГРУЗИТЬ СОХРАНЁННЫЕ ДАННЫЕ
    bool loaded = tryLoadFromJson();

    if (!loaded) {
        // Если нет сохранённых данных, создаём тестовый альбом
        Album* testAlbum = new Album("Мои фото");
        m_rootAlbums.append(testAlbum);
        showMessage("Создан тестовый альбом");
    }

    updateAlbumsTree();

    // Выбираем первый альбом по умолчанию
    if (!m_rootAlbums.isEmpty()) {
        m_currentAlbum = m_rootAlbums.first();
        updatePhotosList();
    }

    showMessage("Готов к работе");
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);

    if (m_previewLabel) {
        const QPixmap* pixmap = m_previewLabel->pixmap();
        if (pixmap && !pixmap->isNull()) {
            QPixmap scaled = pixmap->scaled(m_previewLabel->size(),
                                            Qt::KeepAspectRatio,
                                            Qt::SmoothTransformation);
            m_previewLabel->setPixmap(scaled);
        }
    }
}
MainWindow::~MainWindow()
{
    // Автоматически сохраняем при закрытии
    autoSaveToJson();

    for (Album* album : m_rootAlbums) {
        delete album;
    }
    delete ui;
}

void MainWindow::autoSaveToJson()
{
    QString defaultFileName = "photoalbum.json";

    QJsonObject rootObject;

    // Сохраняем пользователей
    QJsonArray usersArray;

    QJsonObject ownerObject;
    ownerObject["name"] = "Владелец";
    ownerObject["password"] = "admin";
    ownerObject["isAdmin"] = true;
    usersArray.append(ownerObject);

    QJsonObject guestObject;
    guestObject["name"] = "Гость";
    guestObject["password"] = "123";
    guestObject["isAdmin"] = false;
    usersArray.append(guestObject);

    rootObject["users"] = usersArray;

    // Сохраняем альбомы
    QJsonArray albumsArray;
    saveAlbumsToJson(albumsArray, m_rootAlbums);
    rootObject["albums"] = albumsArray;

    // Сохраняем в файл
    QFile file(defaultFileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qDebug() << "Не удалось сохранить:" << defaultFileName;
        return;
    }

    QJsonDocument doc(rootObject);
    file.write(doc.toJson());
    file.close();

    qDebug() << "Автосохранение в:" << defaultFileName;
    showMessage("✅ Данные автоматически сохранены");
}

void MainWindow::toggleTheme()
{
    m_isDarkTheme = !m_isDarkTheme;
    applyTheme(m_isDarkTheme);

    QPushButton* btnTheme = findChild<QPushButton*>("btnTheme");
    if (btnTheme) {
        btnTheme->setText(m_isDarkTheme ? "☀️ Светлая тема" : "🌙 Тёмная тема");
    }
     saveThemeToFile();
}

void MainWindow::applyTheme(bool dark)
{
    if (dark) {
        QString darkStyle =
            "QMainWindow { background-color: #2d2d2d; }"
            "QWidget { background-color: #2d2d2d; color: #ffffff; }"
            "QPushButton { background-color: #3c3c3c; color: #ffffff; border: 1px solid #555; border-radius: 5px; padding: 5px; }"
            "QPushButton:hover { background-color: #4a4a4a; }"
            "QPushButton:pressed { background-color: #2a2a2a; }"
            "QPushButton:disabled { background-color: #555; color: #888; }"
            "QTreeWidget { background-color: #3c3c3c; color: #ffffff; }"
            "QTreeWidget::item { color: #ffffff; }"
            "QTreeWidget::item:hover { background-color: #4a4a4a; }"
            "QTreeWidget::item:selected { background-color: #0078d4; color: #ffffff; }"
            "QListWidget { background-color: #3c3c3c; color: #ffffff; }"
            "QListWidget::item { color: #ffffff; }"
            "QListWidget::item:hover { background-color: #4a4a4a; }"
            "QListWidget::item:selected { background-color: #0078d4; color: #ffffff; }"
            "QLabel { color: #ffffff; background-color: transparent; }"
            "QLineEdit { background-color: #3c3c3c; color: #ffffff; border: 1px solid #555; border-radius: 3px; padding: 3px; }"
            "QComboBox { background-color: #3c3c3c; color: #ffffff; border: 1px solid #555; border-radius: 3px; padding: 3px; }"
            "QComboBox QAbstractItemView { background-color: #3c3c3c; color: #ffffff; }"
            "QDialog { background-color: #2d2d2d; color: #ffffff; }"
            "QMessageBox { background-color: #2d2d2d; color: #ffffff; }"
            "QStatusBar { background-color: #2d2d2d; color: #ffffff; }"
            "QSplitter::handle { background-color: #555; }"
            "QScrollArea { background-color: #2d2d2d; }"
            "QScrollBar:vertical { background-color: #3c3c3c; }"
            "QScrollBar::handle:vertical { background-color: #555; }"
            "QListWidget::item { padding: 5px; }"
            "QTreeWidget::item { padding: 5px; }";

        qApp->setStyleSheet(darkStyle);
    } else {
        qApp->setStyleSheet("");
    }
}

void MainWindow::saveThemeToFile()
{
    QFile file("theme_settings.json");
    if (!file.open(QIODevice::WriteOnly)) return;

    QJsonObject obj;
    obj["darkTheme"] = m_isDarkTheme;

    file.write(QJsonDocument(obj).toJson());
    file.close();
}

void MainWindow::loadThemeFromFile()
{
    QFile file("theme_settings.json");
    if (!file.exists()) return;

    if (!file.open(QIODevice::ReadOnly)) return;

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) return;

    QJsonObject obj = doc.object();
    if (obj.contains("darkTheme")) {
        m_isDarkTheme = obj["darkTheme"].toBool();
        applyTheme(m_isDarkTheme);

        // Обновляем текст кнопки
        QPushButton* btnTheme = findChild<QPushButton*>("btnTheme");
        if (btnTheme) {
            btnTheme->setText(m_isDarkTheme ? "☀️ Светлая тема" : "🌙 Тёмная тема");
        }
    }
}

void MainWindow::onTimeline()
{
    if (m_rootAlbums.isEmpty()) {
        QMessageBox::warning(this, "Хронология", "Нет альбомов для отображения");
        return;
    }

    TimelineDialog dialog(m_rootAlbums, this);
    dialog.exec();
}

void MainWindow::setupUI()
{
    setWindowTitle("Фотоальбом");
    setMinimumSize(900, 600);

    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);

    // Ряд 1
    QHBoxLayout* row1Layout = new QHBoxLayout();
    QPushButton* btnAddAlbum = new QPushButton("📁 Создать альбом");
    QPushButton* btnAddPhoto = new QPushButton("📷 Добавить фото");
    QPushButton* btnEditPhoto = new QPushButton("✏ Редактировать");
    QPushButton* btnDelete = new QPushButton("🗑 Удалить");
    QPushButton* btnSearch = new QPushButton("🔍 Поиск");

    btnAddAlbum->setObjectName("btnAddAlbum");
    btnAddPhoto->setObjectName("btnAddPhoto");
    btnEditPhoto->setObjectName("btnEditPhoto");
    btnDelete->setObjectName("btnDelete");
    btnSearch->setObjectName("btnSearch");

    row1Layout->addWidget(btnAddAlbum);
    row1Layout->addWidget(btnAddPhoto);
    row1Layout->addWidget(btnEditPhoto);
    row1Layout->addWidget(btnDelete);
    row1Layout->addWidget(btnSearch);

    // Ряд 2
    QHBoxLayout* row2Layout = new QHBoxLayout();
    QPushButton* btnExport = new QPushButton("📤 Экспорт");
    QPushButton* btnImport = new QPushButton("📥 Импорт");
    QPushButton* btnTimeline = new QPushButton("📅 Хронология");
    QPushButton* btnSave = new QPushButton("💾 Сохранить");

    btnExport->setObjectName("btnExport");
    btnImport->setObjectName("btnImport");
    btnTimeline->setObjectName("btnTimeline");
    btnSave->setObjectName("btnSave");

    row2Layout->addWidget(btnExport);
    row2Layout->addWidget(btnImport);
    row2Layout->addWidget(btnTimeline);
    row2Layout->addWidget(btnSave);
    row2Layout->addStretch();

    QPushButton* btnTheme = new QPushButton("🌙 Тёмная тема");
    btnTheme->setObjectName("btnTheme");
    connect(btnTheme, &QPushButton::clicked, this, &MainWindow::toggleTheme);
    row2Layout->addWidget(btnTheme);

    m_btnSwitchUser = new QPushButton("👤 Войти");
    m_btnSwitchUser->setObjectName("btnSwitchUser");
    row2Layout->addWidget(m_btnSwitchUser);

    // Дерево альбомов
    m_treeAlbums = new QTreeWidget();
    m_treeAlbums->setHeaderLabel("Альбомы");
    m_treeAlbums->setMinimumWidth(200);

    // Список фото
    m_listPhotos = new QListWidget();
    m_listPhotos->setMinimumWidth(250);

    // ПРАВАЯ ПАНЕЛЬ (НОВЫЙ КОД)
    QWidget* rightPanel = new QWidget();
    QVBoxLayout* rightLayout = new QVBoxLayout(rightPanel);

    m_previewLabel = new QLabel();
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewLabel->setScaledContents(true);
    m_previewLabel->setMinimumSize(250, 250);
    m_previewLabel->setStyleSheet("border: 2px solid gray; border-radius: 5px; background-color: #2d2d2d; color: white;");
    m_previewLabel->setText("📷\n\nВыберите фото");

    m_infoLabel = new QLabel();
    m_infoLabel->setWordWrap(true);
    m_infoLabel->setAlignment(Qt::AlignTop);
    m_infoLabel->setStyleSheet("padding: 10px;");
    m_infoLabel->setText("Информация о фото");

    rightLayout->addWidget(m_previewLabel, 2);
    rightLayout->addWidget(m_infoLabel, 1);

    // ГЛАВНЫЙ СПЛИТТЕР (3 колонки)
    QSplitter* mainSplitter = new QSplitter(Qt::Horizontal);
    mainSplitter->addWidget(m_treeAlbums);
    mainSplitter->addWidget(m_listPhotos);
    mainSplitter->addWidget(rightPanel);

    mainSplitter->setStretchFactor(0, 1);
    mainSplitter->setStretchFactor(1, 2);
    mainSplitter->setStretchFactor(2, 1);

    mainLayout->addLayout(row1Layout);
    mainLayout->addLayout(row2Layout);
    mainLayout->addWidget(mainSplitter);

    // Подключение сигналов
    connect(btnAddAlbum, &QPushButton::clicked, this, &MainWindow::onAddAlbum);
    connect(btnAddPhoto, &QPushButton::clicked, this, &MainWindow::onAddPhoto);
    connect(btnEditPhoto, &QPushButton::clicked, this, &MainWindow::onEditPhoto);
    connect(btnDelete, &QPushButton::clicked, this, &MainWindow::onDeleteItem);
    connect(btnSearch, &QPushButton::clicked, this, &MainWindow::onSearch);
    connect(btnExport, &QPushButton::clicked, this, &MainWindow::onExport);
    connect(btnImport, &QPushButton::clicked, this, &MainWindow::onImport);
    connect(btnTimeline, &QPushButton::clicked, this, &MainWindow::onTimeline);
    connect(btnSave, &QPushButton::clicked, this, &MainWindow::onSave);
    connect(m_btnSwitchUser, &QPushButton::clicked, this, &MainWindow::onSwitchUser);

    connect(m_treeAlbums, &QTreeWidget::itemClicked, this, &MainWindow::onAlbumSelected);
    connect(m_listPhotos, &QListWidget::itemClicked, this, &MainWindow::onPhotoSelected);
    connect(m_listPhotos, &QListWidget::itemDoubleClicked, this, &MainWindow::viewFullPhoto);
}

// ========== ВХОД ПОЛЬЗОВАТЕЛЯ ==========

void MainWindow::showLoginDialog()
{
    LoginDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted && dialog.isAuthenticated()) {
        m_currentUser = dialog.getSelectedUser();
        updateUIForUser();
    } else {
        close();
    }
}

void MainWindow::onSwitchUser()
{
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Смена пользователя",
        "Вы уверены, что хотите сменить пользователя?",
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        showLoginDialog();
    }
}

void MainWindow::updateUIForUser()
{
    bool isAdmin = m_currentUser.isAdmin();

    QPushButton* btnAddAlbum = findChild<QPushButton*>("btnAddAlbum");
    QPushButton* btnAddPhoto = findChild<QPushButton*>("btnAddPhoto");
    QPushButton* btnEditPhoto = findChild<QPushButton*>("btnEditPhoto");
    QPushButton* btnDelete = findChild<QPushButton*>("btnDelete");
    QPushButton* btnExport = findChild<QPushButton*>("btnExport");
    QPushButton* btnImport = findChild<QPushButton*>("btnImport");
    QPushButton* btnSave = findChild<QPushButton*>("btnSave");

    if (btnAddAlbum) btnAddAlbum->setEnabled(isAdmin);
    if (btnAddPhoto) btnAddPhoto->setEnabled(isAdmin);
    if (btnEditPhoto) btnEditPhoto->setEnabled(isAdmin);
    if (btnDelete) btnDelete->setEnabled(isAdmin);
    if (btnExport) btnExport->setEnabled(isAdmin);
    if (btnImport) btnImport->setEnabled(isAdmin);
    if (btnSave) btnSave->setEnabled(isAdmin);

    m_btnSwitchUser->setText("👤 " + m_currentUser.getUsername() + " (выйти)");

    QString title = "📸 Фотоальбом - ";
    title += isAdmin ? "Режим администратора" : "Режим просмотра";
    setWindowTitle(title);

    statusBar()->showMessage("Вы вошли как: " + m_currentUser.getUsername(), 3000);
}

// ========== КНОПКИ ==========

void MainWindow::onAddAlbum()
{
    if (!m_currentUser.isAdmin()) {
        QMessageBox::warning(this, "Доступ запрещён", "Только администратор может создавать альбомы");
        return;
    }

    bool ok;
    QString name = QInputDialog::getText(this, "Новый альбом", "Название:", QLineEdit::Normal, "", &ok);
    if (ok && !name.isEmpty()) {
        Album* newAlbum = new Album(name);
        m_rootAlbums.append(newAlbum);
        updateAlbumsTree();
        showMessage("Альбом '" + name + "' создан");
    }
}

void MainWindow::onAddPhoto()
{
    if (!m_currentUser.isAdmin()) {
        QMessageBox::warning(this, "Доступ запрещён", "Только администратор может добавлять фото");
        return;
    }

    if (!m_currentAlbum) {
        QMessageBox::warning(this, "Ошибка", "Выберите альбом!");
        return;
    }

    QStringList files = QFileDialog::getOpenFileNames(this, "Выберите фото", "",
                                                      "Images (*.png *.jpg *.jpeg *.bmp)");
    if (files.isEmpty()) return;

    for (const QString& file : files) {
        Photo photo(file, "", QDateTime::currentDateTime());
        m_currentAlbum->addPhoto(photo);
    }

    updatePhotosList();
    showMessage("Добавлено " + QString::number(files.size()) + " фото");
}

void MainWindow::onEditPhoto()
{
    if (!m_currentUser.isAdmin()) {
        QMessageBox::warning(this, "Доступ запрещён", "Только администратор может редактировать");
        return;
    }

    if (!m_currentAlbum) {
        QMessageBox::warning(this, "Ошибка", "Выберите альбом!");
        return;
    }

    int currentRow = m_listPhotos->currentRow();
    if (currentRow < 0 || currentRow >= m_currentAlbum->getPhotos().size()) {
        QMessageBox::warning(this, "Ошибка", "Выберите фото для редактирования");
        return;
    }

    Photo& photo = m_currentAlbum->getPhotos()[currentRow];

    QDialog dialog(this);
    dialog.setWindowTitle("Редактирование фото");
    dialog.setMinimumWidth(400);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);

    layout->addWidget(new QLabel("Описание:"));
    QLineEdit* editDesc = new QLineEdit(photo.getDescription());
    layout->addWidget(editDesc);

    layout->addWidget(new QLabel("Теги (через запятую):"));
    QString tagsString;
    for (const Tag& tag : photo.getTags()) {
        if (!tagsString.isEmpty()) tagsString += ", ";
        tagsString += tag.getName();
    }
    QLineEdit* editTags = new QLineEdit(tagsString);
    layout->addWidget(editTags);

    QHBoxLayout* btnLayout = new QHBoxLayout();
    QPushButton* btnSave = new QPushButton("Сохранить");
    QPushButton* btnCancel = new QPushButton("Отмена");
    btnLayout->addWidget(btnSave);
    btnLayout->addWidget(btnCancel);
    layout->addLayout(btnLayout);

    connect(btnSave, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(btnCancel, &QPushButton::clicked, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        photo.setDescription(editDesc->text());

        QStringList tagNames = editTags->text().split(",", QString::SkipEmptyParts);
        QList<Tag> newTags;
        for (const QString& tagName : tagNames) {
            newTags.append(Tag(tagName.trimmed()));
        }
        photo.setTags(newTags);

        updatePhotosList();
        showMessage("Фото обновлено");
    }
}

void MainWindow::onDeleteItem()
{
    if (!m_currentUser.isAdmin()) {
        QMessageBox::warning(this, "Доступ запрещён", "Только администратор может удалять");
        return;
    }

    int photoRow = m_listPhotos->currentRow();
    if (photoRow >= 0 && m_currentAlbum) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, "Удаление",
            "Удалить выбранное фото?",
            QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            m_currentAlbum->removePhotoAt(photoRow);
            updatePhotosList();
            showMessage("Фото удалено");
        }
        return;
    }

    QTreeWidgetItem* currentItem = m_treeAlbums->currentItem();
    if (currentItem) {
        int index = currentItem->data(0, Qt::UserRole).toInt();
        if (index >= 0 && index < m_rootAlbums.size()) {
            QMessageBox::StandardButton reply = QMessageBox::question(
                this, "Удаление",
                "Удалить альбом '" + m_rootAlbums[index]->getName() + "'?",
                QMessageBox::Yes | QMessageBox::No);

            if (reply == QMessageBox::Yes) {
                delete m_rootAlbums[index];
                m_rootAlbums.removeAt(index);
                updateAlbumsTree();
                if (m_currentAlbum == m_rootAlbums[index]) {
                    m_currentAlbum = nullptr;
                    m_listPhotos->clear();
                }
                showMessage("Альбом удалён");
            }
        }
    }
}

void MainWindow::onSearch()
{
    if (m_rootAlbums.isEmpty()) {
        QMessageBox::warning(this, "Поиск", "Нет альбомов для поиска");
        return;
    }

    SearchDialog dialog(m_rootAlbums, this);
    dialog.exec();
}

void MainWindow::onExport()
{
    if (!m_currentUser.isAdmin()) {
        QMessageBox::warning(this, "Доступ запрещён", "Только администратор может экспортировать");
        return;
    }

    if (!m_currentAlbum) {
        QMessageBox::warning(this, "Ошибка", "Выберите альбом для экспорта");
        return;
    }

    QString dirPath = QFileDialog::getExistingDirectory(this, "Выберите папку для экспорта альбома");
    if (dirPath.isEmpty()) return;

    exportAlbum(m_currentAlbum, dirPath);
}

void MainWindow::exportAlbum(Album* album, const QString& path)
{
    if (!album) return;

    // Создаём папку с именем альбома
    QString albumPath = path + "/" + album->getName();
    QDir dir;
    if (!dir.exists(albumPath)) {
        dir.mkdir(albumPath);
    }

    // Создаём JSON объект для альбома
    QJsonObject albumObject;
    albumObject["name"] = album->getName();

    // Сохраняем фото
    QJsonArray photosArray;
    for (const Photo& photo : album->getPhotos()) {
        QJsonObject photoObject;
        photoObject["description"] = photo.getDescription();
        photoObject["dateAdded"] = photo.getDateAdded().toString(Qt::ISODate);

        // Копируем файл фото
        QString fileName = QFileInfo(photo.getFilePath()).fileName();
        QString destPath = albumPath + "/" + fileName;

        if (QFile::copy(photo.getFilePath(), destPath)) {
            photoObject["file"] = fileName;
            qDebug() << "Фото скопировано:" << fileName;
        } else {
            photoObject["file"] = fileName;
            qDebug() << "Не удалось скопировать:" << fileName;
        }

        // Сохраняем теги
        QJsonArray tagsArray;
        for (const Tag& tag : photo.getTags()) {
            tagsArray.append(tag.getName());
        }
        photoObject["tags"] = tagsArray;

        photosArray.append(photoObject);
    }
    albumObject["photos"] = photosArray;

    // Сохраняем подальбомы (рекурсивно)
    QJsonArray subAlbumsArray;
    for (Album* subAlbum : album->getSubAlbums()) {
        exportAlbum(subAlbum, albumPath);

        QJsonObject subAlbumObject;
        subAlbumObject["name"] = subAlbum->getName();
        subAlbumObject["path"] = subAlbum->getName();
        subAlbumsArray.append(subAlbumObject);
    }
    albumObject["subAlbums"] = subAlbumsArray;

    // Сохраняем JSON файл
    QFile file(albumPath + "/album.json");
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(albumObject).toJson());
        file.close();
        showMessage("✅ Альбом '" + album->getName() + "' экспортирован в " + albumPath);
        qDebug() << "Экспортирован альбом:" << album->getName();
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось создать файл album.json");
    }
}

void MainWindow::onImport()
{
    if (!m_currentUser.isAdmin()) {
        QMessageBox::warning(this, "Доступ запрещён", "Только администратор может импортировать");
        return;
    }

    QString dirPath = QFileDialog::getExistingDirectory(this, "Выберите папку с экспортированным альбомом");
    if (dirPath.isEmpty()) return;

    Album* importedAlbum = importAlbum(dirPath);
    if (importedAlbum) {
        m_rootAlbums.append(importedAlbum);
        updateAlbumsTree();
        showMessage("✅ Альбом '" + importedAlbum->getName() + "' импортирован");
    }
}

Album* MainWindow::importAlbum(const QString& path)
{
    // Проверяем наличие album.json
    QFile file(path + "/album.json");
    if (!file.exists()) {
        QMessageBox::warning(this, "Ошибка", "Не найден файл album.json в выбранной папке");
        return nullptr;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть album.json");
        return nullptr;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        QMessageBox::warning(this, "Ошибка", "Ошибка парсинга album.json");
        return nullptr;
    }

    QJsonObject albumObject = doc.object();
    QString albumName = albumObject["name"].toString();

    Album* album = new Album(albumName);

    // Создаём папку photos в проекте, если её нет
    QDir dir;
    if (!dir.exists("photos")) {
        dir.mkdir("photos");
    }

    // Загружаем фото
    if (albumObject.contains("photos")) {
        QJsonArray photosArray = albumObject["photos"].toArray();
        for (const QJsonValue& photoValue : photosArray) {
            QJsonObject photoObject = photoValue.toObject();

            QString fileName = photoObject["file"].toString();
            QString description = photoObject["description"].toString();
            QDateTime dateAdded = QDateTime::fromString(photoObject["dateAdded"].toString(), Qt::ISODate);

            // Путь к фото в папке импорта
            QString sourcePath = path + "/" + fileName;
            QString destPath = "photos/" + fileName;

            if (QFile::exists(sourcePath)) {
                // Копируем фото в папку проекта, если его там нет
                if (!QFile::exists(destPath)) {
                    QFile::copy(sourcePath, destPath);
                }

                Photo photo(destPath, description, dateAdded);

                // Загружаем теги
                if (photoObject.contains("tags")) {
                    QJsonArray tagsArray = photoObject["tags"].toArray();
                    for (const QJsonValue& tagValue : tagsArray) {
                        QString tagName = tagValue.toString();
                        photo.addTag(Tag(tagName));
                    }
                }

                album->addPhoto(photo);
                qDebug() << "Импортировано фото:" << fileName;
            } else {
                qDebug() << "Фото не найдено:" << sourcePath;
            }
        }
    }

    // Загружаем подальбомы
    if (albumObject.contains("subAlbums")) {
        QJsonArray subAlbumsArray = albumObject["subAlbums"].toArray();
        for (const QJsonValue& subValue : subAlbumsArray) {
            QJsonObject subObject = subValue.toObject();
            QString subPath = path + "/" + subObject["path"].toString();

            if (QDir(subPath).exists()) {
                Album* subAlbum = importAlbum(subPath);
                if (subAlbum) {
                    album->addSubAlbum(subAlbum);
                }
            }
        }
    }

    qDebug() << "Импортирован альбом:" << albumName << ", фото:" << album->getPhotos().size();
    return album;
}



void MainWindow::onSave()
{
    if (!m_currentUser.isAdmin()) {
        QMessageBox::warning(this, "Доступ запрещён", "Только администратор может сохранять");
        return;
    }

    // Открываем диалог выбора файла
    QString fileName = QFileDialog::getSaveFileName(this,
                                                    "Сохранить фотоальбом в JSON",
                                                    "photoalbum.json",
                                                    "JSON файлы (*.json)");
    if (fileName.isEmpty()) return;

    // Создаём JSON объект
    QJsonObject rootObject;

    // 1. Сохраняем пользователей
    QJsonArray usersArray;

    QJsonObject ownerObject;
    ownerObject["name"] = "Владелец";
    ownerObject["password"] = "admin";
    ownerObject["isAdmin"] = true;
    usersArray.append(ownerObject);

    QJsonObject guestObject;
    guestObject["name"] = "Гость";
    guestObject["password"] = "123";
    guestObject["isAdmin"] = false;
    usersArray.append(guestObject);

    rootObject["users"] = usersArray;

    // 2. Сохраняем альбомы
    QJsonArray albumsArray;
    saveAlbumsToJson(albumsArray, m_rootAlbums);
    rootObject["albums"] = albumsArray;

    // 3. Сохраняем в файл
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        showMessage("Ошибка: не удалось открыть файл для записи");
        return;
    }

    QJsonDocument doc(rootObject);
    file.write(doc.toJson());
    file.close();

    showMessage("✅ Сохранён JSON файл: " + fileName);
    qDebug() << "Сохранён JSON файл:" << fileName;
}

void MainWindow::saveAlbumsToJson(QJsonArray& albumsArray, const QList<Album*>& albums)
{
    for (Album* album : albums) {
        QJsonObject albumObject;
        albumObject["name"] = album->getName();

        // Сохраняем фото
        QJsonArray photosArray;
        for (const Photo& photo : album->getPhotos()) {
            QJsonObject photoObject;
            photoObject["filePath"] = photo.getFilePath();
            photoObject["description"] = photo.getDescription();
            photoObject["dateAdded"] = photo.getDateAdded().toString(Qt::ISODate);

            // Сохраняем теги
            QJsonArray tagsArray;
            for (const Tag& tag : photo.getTags()) {
                tagsArray.append(tag.getName());
            }
            photoObject["tags"] = tagsArray;

            photosArray.append(photoObject);
        }
        albumObject["photos"] = photosArray;

        // Сохраняем подальбомы
        QJsonArray subAlbumsArray;
        saveAlbumsToJson(subAlbumsArray, album->getSubAlbums());
        albumObject["subAlbums"] = subAlbumsArray;

        albumsArray.append(albumObject);
    }
}

void MainWindow::onLoadFromJson()
{
    if (!m_currentUser.isAdmin()) {
        QMessageBox::warning(this, "Доступ запрещён", "Только администратор может загружать");
        return;
    }

    // Открываем диалог выбора файла
    QString fileName = QFileDialog::getOpenFileName(this,
                                                    "Загрузить фотоальбом из JSON",
                                                    "",
                                                    "JSON файлы (*.json)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        showMessage("Ошибка: не удалось открыть файл для чтения");
        return;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        QMessageBox::warning(this, "Ошибка", "Ошибка парсинга JSON файла");
        return;
    }

    QJsonObject rootObject = doc.object();

    // Очищаем текущие данные
    for (Album* album : m_rootAlbums) {
        delete album;
    }
    m_rootAlbums.clear();

    // Загружаем альбомы
    if (rootObject.contains("albums")) {
        QJsonArray albumsArray = rootObject["albums"].toArray();
        loadAlbumsFromJson(albumsArray, m_rootAlbums);
    }

    // Создаём тестовый альбом, если ничего не загрузилось
    if (m_rootAlbums.isEmpty()) {
        Album* testAlbum = new Album("Мои фото");
        m_rootAlbums.append(testAlbum);
    }

    updateAlbumsTree();

    // Выбираем первый альбом по умолчанию
    if (!m_rootAlbums.isEmpty()) {
        m_currentAlbum = m_rootAlbums.first();
        updatePhotosList();
    }

    showMessage("✅ Загружен JSON файл: " + fileName);
    qDebug() << "Загружен JSON файл:" << fileName;
}

bool MainWindow::tryLoadFromJson()
{
    // Проверяем, существует ли файл photoalbum.json в папке программы
    QString defaultFileName = "photoalbum.json";

    if (!QFile::exists(defaultFileName)) {
        qDebug() << "Файл" << defaultFileName << "не найден";
        return false;
    }

    QFile file(defaultFileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "Не удалось открыть файл:" << defaultFileName;
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        qDebug() << "Ошибка парсинга JSON файла";
        return false;
    }

    QJsonObject rootObject = doc.object();

    // Очищаем текущие данные
    for (Album* album : m_rootAlbums) {
        delete album;
    }
    m_rootAlbums.clear();

    // Загружаем альбомы
    if (rootObject.contains("albums")) {
        QJsonArray albumsArray = rootObject["albums"].toArray();
        loadAlbumsFromJson(albumsArray, m_rootAlbums);
    }

    qDebug() << "Загружено альбомов:" << m_rootAlbums.size();

    if (!m_rootAlbums.isEmpty()) {
        showMessage("✅ Автоматически загружены данные из " + defaultFileName);
        return true;
    }

    return false;
}


void MainWindow::loadAlbumsFromJson(const QJsonArray& albumsArray, QList<Album*>& albums)
{
    for (const QJsonValue& albumValue : albumsArray) {
        QJsonObject albumObject = albumValue.toObject();

        QString name = albumObject["name"].toString();
        Album* album = new Album(name);

        qDebug() << "Загрузка альбома:" << name;

        // Загружаем фото
        if (albumObject.contains("photos")) {
            QJsonArray photosArray = albumObject["photos"].toArray();
            for (const QJsonValue& photoValue : photosArray) {
                QJsonObject photoObject = photoValue.toObject();

                QString filePath = photoObject["filePath"].toString();
                QString description = photoObject["description"].toString();
                QDateTime dateAdded = QDateTime::fromString(photoObject["dateAdded"].toString(), Qt::ISODate);

                Photo photo(filePath, description, dateAdded);

                // Загружаем теги
                if (photoObject.contains("tags")) {
                    QJsonArray tagsArray = photoObject["tags"].toArray();
                    for (const QJsonValue& tagValue : tagsArray) {
                        QString tagName = tagValue.toString();
                        photo.addTag(Tag(tagName));
                    }
                }

                album->addPhoto(photo);
            }
        }

        // Загружаем подальбомы
        if (albumObject.contains("subAlbums")) {
            QJsonArray subAlbumsArray = albumObject["subAlbums"].toArray();
            QList<Album*> subAlbums;
            loadAlbumsFromJson(subAlbumsArray, subAlbums);
            for (Album* subAlbum : subAlbums) {
                album->addSubAlbum(subAlbum);
            }
        }

        albums.append(album);
        qDebug() << "  Загружено фото:" << album->getPhotos().size();
    }
}

void MainWindow::viewFullPhoto()
{
    if (!m_currentAlbum) {
        QMessageBox::warning(this, "Ошибка", "Нет выбранного альбома");
        return;
    }

    int currentRow = m_listPhotos->currentRow();
    if (currentRow < 0 || currentRow >= m_currentAlbum->getPhotos().size()) {
        QMessageBox::warning(this, "Ошибка", "Выберите фото");
        return;
    }

    Photo photo = m_currentAlbum->getPhotos()[currentRow];
    QString filePath = photo.getFilePath();

    if (!QFile::exists(filePath)) {
        QMessageBox::warning(this, "Ошибка", "Файл не найден: " + filePath);
        return;
    }

    QDialog* viewer = new QDialog(this);
    viewer->setWindowTitle("Просмотр фото - " + QFileInfo(filePath).fileName());
    viewer->setMinimumSize(800, 600);

    QVBoxLayout* layout = new QVBoxLayout(viewer);

    QScrollArea* scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);

    QLabel* imageLabel = new QLabel();
    QPixmap pixmap(filePath);
    imageLabel->setPixmap(pixmap);
    imageLabel->setAlignment(Qt::AlignCenter);

    scrollArea->setWidget(imageLabel);

    // Формируем информацию о фото с тегами
    QString infoText = QString("📷 %1 | 📅 %2 | 📏 %3x%4 | 💬 %5")
        .arg(QFileInfo(filePath).fileName())
        .arg(photo.getDateAdded().toString("dd.MM.yyyy"))
        .arg(pixmap.width())
        .arg(pixmap.height())
        .arg(photo.getDescription().isEmpty() ? "нет описания" : photo.getDescription());

    // Добавляем теги
    QList<Tag> tags = photo.getTags();
    if (!tags.isEmpty()) {
        QStringList tagNames;
        for (const Tag& tag : tags) {
            tagNames.append("#" + tag.getName());
        }
        infoText += "\n🏷 Теги: " + tagNames.join(", ");
    }

    QLabel* infoLabel = new QLabel(infoText);
    infoLabel->setWordWrap(true);
    infoLabel->setAlignment(Qt::AlignCenter);
    infoLabel->setStyleSheet("padding: 10px; background-color: rgba(0,0,0,0.7); color: white; border-radius: 5px;");

    QPushButton* btnClose = new QPushButton("Закрыть");
    connect(btnClose, &QPushButton::clicked, viewer, &QDialog::close);

    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    btnLayout->addWidget(btnClose);
    btnLayout->addStretch();

    layout->addWidget(scrollArea, 1);
    layout->addWidget(infoLabel);
    layout->addLayout(btnLayout);

    viewer->exec();
    delete viewer;
}

// ========== ОБНОВЛЕНИЕ ИНТЕРФЕЙСА ==========

void MainWindow::updateAlbumsTree()
{
    m_treeAlbums->clear();

    for (int i = 0; i < m_rootAlbums.size(); ++i) {
        QTreeWidgetItem* item = new QTreeWidgetItem(m_treeAlbums);
        item->setText(0, m_rootAlbums[i]->getName());
        item->setData(0, Qt::UserRole, i);
    }
}

void MainWindow::updatePhotosList()
{
    m_listPhotos->clear();
    if (!m_currentAlbum) return;

    for (int i = 0; i < m_currentAlbum->getPhotos().size(); ++i) {
        const Photo& photo = m_currentAlbum->getPhotos()[i];

        QString text = QFileInfo(photo.getFilePath()).fileName();
        if (!photo.getDescription().isEmpty()) {
            text += " - " + photo.getDescription();
        }

        QListWidgetItem* item = new QListWidgetItem(text);
        item->setData(Qt::UserRole, photo.getFilePath());  // ← сохраняем путь

        QPixmap pixmap(photo.getFilePath());
        if (!pixmap.isNull()) {
            QPixmap thumbnail = pixmap.scaled(50, 50, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            item->setIcon(QIcon(thumbnail));
        }

        m_listPhotos->addItem(item);
    }
}

void MainWindow::onAlbumSelected(QTreeWidgetItem* item, int column)
{
    Q_UNUSED(column);
    if (item) {
        int index = item->data(0, Qt::UserRole).toInt();
        if (index >= 0 && index < m_rootAlbums.size()) {
            m_currentAlbum = m_rootAlbums[index];
            updatePhotosList();
            showMessage("Выбран альбом: " + m_currentAlbum->getName());
        }
    }
}


void MainWindow::onPhotoSelected(QListWidgetItem* item)
{
    if (!item || !m_currentAlbum) return;

    QString filePath = item->data(Qt::UserRole).toString();

    // Загружаем фото в previewLabel
    if (QFile::exists(filePath)) {
        QPixmap pixmap(filePath);
        if (!pixmap.isNull()) {
            QPixmap scaled = pixmap.scaled(m_previewLabel->size(),
                                           Qt::KeepAspectRatio,
                                           Qt::SmoothTransformation);
            m_previewLabel->setPixmap(scaled);
        } else {
            m_previewLabel->setText("❌\nНе удалось загрузить");
        }
    } else {
        m_previewLabel->setText("❌\nФайл не найден");
    }

    // Ищем фото в альбоме, чтобы показать описание и теги
    for (const Photo& photo : m_currentAlbum->getPhotos()) {
        if (photo.getFilePath() == filePath) {
            QString info;
            info += "📁 <b>Файл:</b> " + QFileInfo(filePath).fileName() + "<br>";
            info += "📝 <b>Описание:</b> " + (photo.getDescription().isEmpty() ? "нет" : photo.getDescription()) + "<br>";
            info += "📅 <b>Дата:</b> " + photo.getDateAdded().toString("dd.MM.yyyy HH:mm") + "<br>";

            QList<Tag> tags = photo.getTags();
            if (tags.isEmpty()) {
                info += "🏷 <b>Теги:</b> нет<br>";
            } else {
                info += "🏷 <b>Теги:</b> ";
                QStringList tagNames;
                for (const Tag& tag : tags) {
                    tagNames.append("#" + tag.getName());
                }
                info += tagNames.join(", ") + "<br>";
            }

            info += "📏 <b>Размер:</b> " + QString::number(QFileInfo(filePath).size() / 1024) + " KB";
            m_infoLabel->setText(info);
            break;
        }
    }

    showMessage("Выбрано фото: " + QFileInfo(filePath).fileName());
}

void MainWindow::showMessage(const QString& msg)
{
    statusBar()->showMessage(msg, 3000);
    qDebug() << msg;
}
