#include "timelinedialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFileInfo>
#include <QPixmap>
#include <QIcon>
#include <QMessageBox>
#include <QMap>
#include <QDate>
#include <QScrollArea>

TimelineDialog::TimelineDialog(const QList<Album*>& albums, QWidget *parent)
    : QDialog(parent)
    , m_albums(albums)
{
    setWindowTitle("📅 Хронология фотографий");
    setMinimumSize(600, 500);
    setModal(true);
    
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    
    // Заголовок
    QLabel* titleLabel = new QLabel("📅 ХРОНОЛОГИЯ ФОТОГРАФИЙ");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 14px; font-weight: bold; margin: 10px;");
    mainLayout->addWidget(titleLabel);
    
    // Список хронологии
    m_listTimeline = new QListWidget();
    mainLayout->addWidget(m_listTimeline);
    
    // Информация о выбранном фото
    QLabel* infoTitle = new QLabel("📷 Информация о фото:");
    infoTitle->setStyleSheet("font-weight: bold; margin-top: 10px;");
    mainLayout->addWidget(infoTitle);
    
    m_lblInfo = new QLabel();
    m_lblInfo->setWordWrap(true);
    m_lblInfo->setStyleSheet("background-color: #f5f5f5; padding: 10px; border-radius: 5px;");
    mainLayout->addWidget(m_lblInfo);
    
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
        "💡 Фотографии отсортированы по дате (сначала новые)\n"
        "Двойной клик по фото - открыть в полный размер"
    );
    hintLabel->setStyleSheet("color: gray; font-size: 10px; margin-top: 10px;");
    mainLayout->addWidget(hintLabel);
    
    connect(m_listTimeline, &QListWidget::itemClicked, this, &TimelineDialog::onPhotoSelected);
    connect(m_listTimeline, &QListWidget::itemDoubleClicked, [this](QListWidgetItem* item) {
        if (item) {
            int row = m_listTimeline->currentRow();
            if (row >= 0 && row < m_allPhotos.size()) {
                Photo photo = m_allPhotos[row];
                QString filePath = photo.getFilePath();
                if (QFile::exists(filePath)) {
                    QPixmap pixmap(filePath);
                    if (!pixmap.isNull()) {
                        QDialog* viewer = new QDialog(this);
                        viewer->setWindowTitle("Просмотр фото - " + QFileInfo(filePath).fileName());
                        viewer->setMinimumSize(800, 600);
                        
                        QVBoxLayout* layout = new QVBoxLayout(viewer);
                        QScrollArea* scrollArea = new QScrollArea();
                        scrollArea->setWidgetResizable(true);
                        
                        QLabel* imageLabel = new QLabel();
                        imageLabel->setPixmap(pixmap);
                        imageLabel->setAlignment(Qt::AlignCenter);
                        scrollArea->setWidget(imageLabel);
                        
                        QPushButton* btnClose = new QPushButton("Закрыть");
                        connect(btnClose, &QPushButton::clicked, viewer, &QDialog::close);
                        
                        layout->addWidget(scrollArea);
                        layout->addWidget(btnClose);
                        
                        viewer->exec();
                        delete viewer;
                    }
                }
            }
        }
    });
    
    buildTimeline();
}

TimelineDialog::~TimelineDialog()
{
}

void TimelineDialog::buildTimeline()
{
    m_listTimeline->clear();
    m_allPhotos.clear();
    
    // Собираем все фото из всех альбомов
    for (Album* album : m_albums) {
        m_allPhotos.append(album->getAllPhotosRecursive());
    }
    
    if (m_allPhotos.isEmpty()) {
        QListWidgetItem* emptyItem = new QListWidgetItem("📭 Нет фотографий для отображения");
        emptyItem->setTextAlignment(Qt::AlignCenter);
        m_listTimeline->addItem(emptyItem);
        return;
    }
    
    // Сортируем по дате (от новых к старым)
    std::sort(m_allPhotos.begin(), m_allPhotos.end(),
        [](const Photo& a, const Photo& b) {
            return a.getDateAdded() > b.getDateAdded();
        });
    
    // Группируем по годам
    QMap<int, QList<Photo>> groupedByYear;
    for (const Photo& photo : m_allPhotos) {
        int year = photo.getDateAdded().date().year();
        groupedByYear[year].append(photo);
    }
    
    // Заполняем список с группировкой
    for (auto it = groupedByYear.begin(); it != groupedByYear.end(); ++it) {
        int year = it.key();
        QList<Photo> yearPhotos = it.value();
        
        // Заголовок года
        QListWidgetItem* yearItem = new QListWidgetItem();
        yearItem->setText(QString("📁 %1 (%2 фото)").arg(year).arg(yearPhotos.size()));
        yearItem->setBackground(Qt::lightGray);
        yearItem->setFlags(Qt::NoItemFlags);  // нельзя выбрать
        yearItem->setForeground(Qt::black);
        m_listTimeline->addItem(yearItem);
        
        // Фото за этот год
        for (const Photo& photo : yearPhotos) {
            QString text = QString("  📷 %1 - %2")
                .arg(photo.getDateAdded().toString("dd.MM.yyyy HH:mm"))
                .arg(photo.getDescription().isEmpty() ? 
                     QFileInfo(photo.getFilePath()).fileName() : 
                     photo.getDescription());
            
            QListWidgetItem* photoItem = new QListWidgetItem(text);
            
            // Добавляем миниатюру
            QPixmap pixmap(photo.getFilePath());
            if (!pixmap.isNull()) {
                QPixmap thumbnail = pixmap.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                photoItem->setIcon(QIcon(thumbnail));
            }
            
            m_listTimeline->addItem(photoItem);
        }
    }
}

void TimelineDialog::onPhotoSelected(QListWidgetItem* item)
{
    if (!item) return;
    
    // Проверяем, что это не заголовок года
    if (item->flags() == Qt::NoItemFlags) return;
    
    int row = m_listTimeline->currentRow();
    // Нужно найти реальный индекс в m_allPhotos
    // Упрощённо: ищем по тексту
    
    QString itemText = item->text();
    for (const Photo& photo : m_allPhotos) {
        QString photoText = QString("%1 - %2")
            .arg(photo.getDateAdded().toString("dd.MM.yyyy HH:mm"))
            .arg(photo.getDescription().isEmpty() ? 
                 QFileInfo(photo.getFilePath()).fileName() : 
                 photo.getDescription());
        
        if (itemText.contains(photo.getDateAdded().toString("dd.MM.yyyy"))) {
            showPhotoInfo(photo);
            break;
        }
    }
}

void TimelineDialog::showPhotoInfo(const Photo& photo)
{
    QString info;
    info += "📁 Файл: " + QFileInfo(photo.getFilePath()).fileName() + "\n";
    info += "📝 Описание: " + (photo.getDescription().isEmpty() ? "нет" : photo.getDescription()) + "\n";
    info += "📅 Дата добавления: " + photo.getDateAdded().toString("dd.MM.yyyy HH:mm:ss") + "\n";
    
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
    
    m_lblInfo->setText(info);
}
