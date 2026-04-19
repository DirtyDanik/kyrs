#include "searchdialog.h"
#include "searchbydescription.h"
#include "searchbytag.h"
#include "searchbydate.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QFileInfo>
#include <QPixmap>
#include <QIcon>

SearchDialog::SearchDialog(const QList<Album*>& albums, QWidget *parent)
    : QDialog(parent)
    , m_albums(albums)
{
    setWindowTitle("🔍 Поиск фотографий");
    setMinimumSize(600, 500);
    setModal(true);
    
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    
    // Заголовок
    QLabel* titleLabel = new QLabel("🔍 ПОИСК ФОТОГРАФИЙ");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 14px; font-weight: bold; margin: 10px;");
    mainLayout->addWidget(titleLabel);
    
    // Тип поиска
    QHBoxLayout* strategyLayout = new QHBoxLayout();
    strategyLayout->addWidget(new QLabel("Тип поиска:"));
    m_comboStrategy = new QComboBox();
    m_comboStrategy->addItems({"📝 По описанию", "🏷 По тегу", "📅 По дате"});
    strategyLayout->addWidget(m_comboStrategy);
    strategyLayout->addStretch();
    mainLayout->addLayout(strategyLayout);
    
    // Поисковый запрос
    QHBoxLayout* queryLayout = new QHBoxLayout();
    queryLayout->addWidget(new QLabel("Запрос:"));
    m_editQuery = new QLineEdit();
    m_editQuery->setPlaceholderText("Введите текст для поиска...");
    m_btnSearch = new QPushButton("🔍 Искать");
    queryLayout->addWidget(m_editQuery);
    queryLayout->addWidget(m_btnSearch);
    mainLayout->addLayout(queryLayout);
    
    // Результаты
    m_lblResultCount = new QLabel("📊 Найдено: 0");
    m_lblResultCount->setStyleSheet("font-weight: bold; margin-top: 10px;");
    mainLayout->addWidget(m_lblResultCount);
    
    m_listResults = new QListWidget();
    m_listResults->setMinimumHeight(200);
    mainLayout->addWidget(m_listResults);
    
    // Информация о выбранном фото
    QLabel* infoTitle = new QLabel("📷 Информация о фото:");
    infoTitle->setStyleSheet("font-weight: bold; margin-top: 10px;");
    mainLayout->addWidget(infoTitle);
    
    m_lblPhotoInfo = new QLabel();
    m_lblPhotoInfo->setWordWrap(true);
    m_lblPhotoInfo->setStyleSheet(" padding: 10px; border-radius: 5px;");
    mainLayout->addWidget(m_lblPhotoInfo);
    
    // Кнопка закрытия
    QPushButton* btnClose = new QPushButton("Закрыть");
    connect(btnClose, &QPushButton::clicked, this, &QDialog::close);
    QHBoxLayout* closeLayout = new QHBoxLayout();
    closeLayout->addStretch();
    closeLayout->addWidget(btnClose);
    closeLayout->addStretch();
    mainLayout->addLayout(closeLayout);
    
    // Подсказка
    QLabel* hintLabel = new QLabel(
        "💡 Подсказка:\n"
        "• По описанию: введите любое слово из описания\n"
        "• По тегу: введите название тега (например: отпуск, семья)\n"
        "• По дате: введите дату в формате ГГГГ-ММ-ДД или ДД.ММ.ГГГГ"
    );
    hintLabel->setStyleSheet("color: gray; font-size: 10px; margin-top: 10px;");
    hintLabel->setWordWrap(true);
    mainLayout->addWidget(hintLabel);
    
    // Подключаем сигналы
    connect(m_btnSearch, &QPushButton::clicked, this, &SearchDialog::onSearch);
    connect(m_comboStrategy, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SearchDialog::onStrategyChanged);
    connect(m_listResults, &QListWidget::itemClicked, this, &SearchDialog::onResultClicked);
}

SearchDialog::~SearchDialog()
{
}

void SearchDialog::onStrategyChanged(int index)
{
    switch(index) {
    case 0:
        m_editQuery->setPlaceholderText("Введите слово для поиска в описании...");
        break;
    case 1:
        m_editQuery->setPlaceholderText("Введите тег (например: отпуск, семья, море)...");
        break;
    case 2:
        m_editQuery->setPlaceholderText("Введите дату (например: 2024-12-31 или 31.12.2024)...");
        break;
    }
    m_editQuery->clear();
    m_listResults->clear();
    m_lblResultCount->setText("📊 Найдено: 0");
    m_lblPhotoInfo->clear();
}

void SearchDialog::onSearch()
{
    QString query = m_editQuery->text().trimmed();
    if (query.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите поисковый запрос!");
        return;
    }
    
    // Собираем все фото из всех альбомов
    QList<Photo> allPhotos;
    for (Album* album : m_albums) {
        allPhotos.append(album->getAllPhotosRecursive());
    }
    
    if (allPhotos.isEmpty()) {
        QMessageBox::information(this, "Поиск", "Нет фотографий для поиска");
        return;
    }
    
    // Выбираем стратегию в зависимости от выбранного типа
    int strategyIndex = m_comboStrategy->currentIndex();
    SearchStrategy* strategy = nullptr;
    
    switch(strategyIndex) {
    case 0:
        strategy = new SearchByDescription();
        break;
    case 1:
        strategy = new SearchByTag();
        break;
    case 2:
        strategy = new SearchByDate();
        break;
    }
    
    if (strategy) {
        m_lastResults = strategy->search(allPhotos, query);
        delete strategy;
    }
    
    // Отображаем результаты
    m_listResults->clear();
    
    if (m_lastResults.isEmpty()) {
        m_lblResultCount->setText("📊 Найдено: 0");
        QMessageBox::information(this, "Поиск", "Ничего не найдено");
        return;
    }
    
    for (const Photo& photo : m_lastResults) {
        QString text = QString("📷 %1").arg(QFileInfo(photo.getFilePath()).fileName());
        if (!photo.getDescription().isEmpty()) {
            text += " - " + photo.getDescription();
        }
        
        QListWidgetItem* item = new QListWidgetItem(text);
        
        // Добавляем миниатюру
        QPixmap pixmap(photo.getFilePath());
        if (!pixmap.isNull()) {
            QPixmap thumbnail = pixmap.scaled(40, 40, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            item->setIcon(QIcon(thumbnail));
        }
        
        m_listResults->addItem(item);
    }
    
    m_lblResultCount->setText(QString("📊 Найдено: %1 фото").arg(m_lastResults.size()));
}

void SearchDialog::onResultClicked(QListWidgetItem* item)
{
    int row = m_listResults->currentRow();
    if (row >= 0 && row < m_lastResults.size()) {
        showPhotoInfo(m_lastResults[row]);
    }
}

void SearchDialog::showPhotoInfo(const Photo& photo)
{
    QString info;
    info += "📁 Файл: " + QFileInfo(photo.getFilePath()).fileName() + "\n";
    info += "📝 Описание: " + (photo.getDescription().isEmpty() ? "нет" : photo.getDescription()) + "\n";
    info += "📅 Дата добавления: " + photo.getDateAdded().toString("dd.MM.yyyy hh:mm") + "\n";
    
    // Теги
    QList<Tag> tags = photo.getTags();
    if (tags.isEmpty()) {
        info += "🏷 Теги: нет\n";
    } else {
        info += "🏷 Теги: ";
        QStringList tagNames;
        for (const Tag& tag : tags) {
            tagNames.append(tag.getName());
        }
        info += tagNames.join(", ") + "\n";
    }
    
    info += "📏 Размер: " + QString::number(QFileInfo(photo.getFilePath()).size() / 1024) + " KB";
    
    m_lblPhotoInfo->setText(info);
}
