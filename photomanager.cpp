#include "photomanager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QDebug>
#include <QDir>
#include <QBuffer>
#include <QImage>

PhotoManager::PhotoManager(QObject *parent)
    : QObject(parent)
    , m_currentUser(nullptr)
    , m_rootAlbum(new Album("Корневой альбом"))
    , m_searchStrategy(nullptr)
{
    // Добавляем тестовых пользователей
    m_users.append(User("admin", "admin123", true));
    m_users.append(User("user1", "user123", false));
}

void PhotoManager::addUser(const User& user)
{
    m_users.append(user);
}

bool PhotoManager::authenticateUser(const QString& name, const QString& password)
{
    for (User& user : m_users) {
        if (user.getName() == name && user.getPassword() == password) {
            m_currentUser = &user;
            return true;
        }
    }
    return false;
}

void PhotoManager::addAlbum(Album* parent, Album* album)
{
    if (parent && album) {
        parent->addAlbum(album);
    }
}

void PhotoManager::removeAlbum(Album* album)
{
    if (album && album != m_rootAlbum) {
        delete album;
    }
}

void PhotoManager::setSearchStrategy(SearchStrategy* strategy)
{
    m_searchStrategy = strategy;
}

QList<Photo> PhotoManager::searchPhotos(const QString& query)
{
    if (!m_searchStrategy || !m_rootAlbum) {
        return QList<Photo>();
    }

    QList<Photo> allPhotos = m_rootAlbum->getAllPhotosRecursive();
    return m_searchStrategy->search(allPhotos, query);
}

bool PhotoManager::saveToJson(const QString& filename)
{
    QJsonObject rootObj;

    // Сохраняем пользователей
    QJsonArray usersArray;
    for (const User& user : m_users) {
        QJsonObject userObj;
        userObj["name"] = user.getName();
        userObj["password"] = user.getPassword();
        userObj["isAdmin"] = user.isAdmin();
        usersArray.append(userObj);
    }
    rootObj["users"] = usersArray;

    // Сохраняем альбомы рекурсивно
    rootObj["albums"] = saveAlbumToJson(m_rootAlbum);

    QJsonDocument doc(rootObj);
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly)) {
        qDebug() << "Не удалось открыть файл для записи:" << filename;
        return false;
    }

    file.write(doc.toJson());
    file.close();
    return true;
}

QJsonArray PhotoManager::saveAlbumToJson(Album* album)
{
    QJsonArray albumsArray;

    for (Album* child : album->getChildAlbums()) {
        QJsonObject albumObj;
        albumObj["name"] = child->getName();

        // Сохраняем фото в альбоме
        QJsonArray photosArray;
        for (const Photo& photo : child->getPhotos()) {
            QJsonObject photoObj;
            photoObj["filePath"] = photo.getFilePath();
            photoObj["description"] = photo.getDescription();
            photoObj["dateAdded"] = photo.getDateAdded().toString(Qt::ISODate);

            // Сохраняем теги
            QJsonArray tagsArray;
            for (const Tag& tag : photo.getTags()) {
                QJsonObject tagObj;
                tagObj["name"] = tag.getName();
                tagObj["color"] = tag.getColor().name();
                tagsArray.append(tagObj);
            }
            photoObj["tags"] = tagsArray;
            photosArray.append(photoObj);
        }
        albumObj["photos"] = photosArray;

        // Рекурсивно сохраняем подальбомы
        albumObj["children"] = saveAlbumToJson(child);

        albumsArray.append(albumObj);
    }

    return albumsArray;
}

bool PhotoManager::loadFromJson(const QString& filename)
{
    QFile file(filename);
    if (!file.exists()) {
        qDebug() << "Файл не существует, создаём новый:" << filename;
        return true;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Не удалось открыть файл для чтения:" << filename;
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        qDebug() << "Ошибка парсинга JSON";
        return false;
    }

    QJsonObject rootObj = doc.object();

    // Загружаем пользователей
    if (rootObj.contains("users")) {
        m_users.clear();
        QJsonArray usersArray = rootObj["users"].toArray();
        for (const QJsonValue& value : usersArray) {
            QJsonObject userObj = value.toObject();
            User user(
                userObj["name"].toString(),
                userObj["password"].toString(),
                userObj["isAdmin"].toBool()
            );
            m_users.append(user);
        }
    }

    // Загружаем альбомы
    if (rootObj.contains("albums")) {
        delete m_rootAlbum;
        m_rootAlbum = new Album("Корневой альбом");
        QJsonArray albumsArray = rootObj["albums"].toArray();
        loadAlbumFromJson(m_rootAlbum, albumsArray);
    }

    return true;
}

void PhotoManager::loadAlbumFromJson(Album* parent, const QJsonArray& albumsArray)
{
    for (const QJsonValue& albumValue : albumsArray) {
        QJsonObject albumObj = albumValue.toObject();
        Album* album = new Album(albumObj["name"].toString());

        // Загружаем фото
        if (albumObj.contains("photos")) {
            QJsonArray photosArray = albumObj["photos"].toArray();
            for (const QJsonValue& photoValue : photosArray) {
                QJsonObject photoObj = photoValue.toObject();
                Photo photo(
                    photoObj["filePath"].toString(),
                    photoObj["description"].toString(),
                    QDateTime::fromString(photoObj["dateAdded"].toString(), Qt::ISODate)
                );

                // Загружаем теги
                if (photoObj.contains("tags")) {
                    QJsonArray tagsArray = photoObj["tags"].toArray();
                    for (const QJsonValue& tagValue : tagsArray) {
                        QJsonObject tagObj = tagValue.toObject();
                        Tag tag(
                            tagObj["name"].toString(),
                            QColor(tagObj["color"].toString())
                        );
                        photo.addTag(tag);
                    }
                }

                album->addPhoto(photo);
            }
        }

        // Рекурсивно загружаем подальбомы
        if (albumObj.contains("children")) {
            loadAlbumFromJson(album, albumObj["children"].toArray());
        }

        parent->addAlbum(album);
    }
}

bool PhotoManager::exportAlbum(Album* album, const QString& path)
{
    if (!album) return false;

    QDir dir(path);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QJsonObject albumObj;
    albumObj["name"] = album->getName();

    QJsonArray photosArray;
    for (const Photo& photo : album->getPhotos()) {
        QJsonObject photoObj;
        photoObj["description"] = photo.getDescription();
        photoObj["dateAdded"] = photo.getDateAdded().toString(Qt::ISODate);

        QString fileName = QFileInfo(photo.getFilePath()).fileName();
        QString destPath = path + "/" + fileName;
        QFile::copy(photo.getFilePath(), destPath);
        photoObj["file"] = fileName;

        QJsonArray tagsArray;
        for (const Tag& tag : photo.getTags()) {
            tagsArray.append(tag.getName());
        }
        photoObj["tags"] = tagsArray;
        photosArray.append(photoObj);
    }
    albumObj["photos"] = photosArray;

    QJsonDocument doc(albumObj);
    QFile file(path + "/album.json");
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    file.write(doc.toJson());
    file.close();

    return true;
}

bool PhotoManager::importAlbum(const QString& path)
{
    QFile file(path + "/album.json");
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) return false;

    QJsonObject albumObj = doc.object();
    Album* newAlbum = new Album(albumObj["name"].toString());

    QJsonArray photosArray = albumObj["photos"].toArray();
    for (const QJsonValue& photoValue : photosArray) {
        QJsonObject photoObj = photoValue.toObject();
        QString fileName = photoObj["file"].toString();
        QString fullPath = path + "/" + fileName;

        Photo photo(
            fullPath,
            photoObj["description"].toString(),
            QDateTime::fromString(photoObj["dateAdded"].toString(), Qt::ISODate)
        );

        QJsonArray tagsArray = photoObj["tags"].toArray();
        for (const QJsonValue& tagValue : tagsArray) {
            Tag tag(tagValue.toString());
            photo.addTag(tag);
        }

        newAlbum->addPhoto(photo);
    }

    m_rootAlbum->addAlbum(newAlbum);
    return true;
}
