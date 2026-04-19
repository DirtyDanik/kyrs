#ifndef PHOTOMANAGER_H
#define PHOTOMANAGER_H

#include <QObject>
#include <QList>
#include "user.h"
#include "album.h"
#include "searchstrategy.h"

class PhotoManager : public QObject
{
    Q_OBJECT
public:
    explicit PhotoManager(QObject *parent = nullptr);

    // Управление пользователями
    void addUser(const User& user);
    bool authenticateUser(const QString& name, const QString& password);
    User* getCurrentUser() { return m_currentUser; }
    void setCurrentUser(User* user) { m_currentUser = user; }

    // Управление альбомами
    Album* getRootAlbum() { return m_rootAlbum; }
    void addAlbum(Album* parent, Album* album);
    void removeAlbum(Album* album);

    // Поиск с использованием стратегии
    void setSearchStrategy(SearchStrategy* strategy);
    QList<Photo> searchPhotos(const QString& query);

    // Сохранение/загрузка
    bool saveToJson(const QString& filename);
    bool loadFromJson(const QString& filename);

    // Импорт/экспорт альбома
    bool exportAlbum(Album* album, const QString& path);
    bool importAlbum(const QString& path);

private:
    QList<User> m_users;
    User* m_currentUser;
    Album* m_rootAlbum;
    SearchStrategy* m_searchStrategy;
};

#endif // PHOTOMANAGER_H
