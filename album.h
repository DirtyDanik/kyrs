#ifndef ALBUM_H
#define ALBUM_H

#include <QString>
#include <QList>
#include "photo.h"

class Album
{
public:
    Album();
    explicit Album(const QString& name);
    ~Album();

    QString getName() const { return m_name; }
    QList<Album*> getSubAlbums() const { return m_subAlbums; }
    QList<Album*>& getSubAlbumsRef() { return m_subAlbums; }
    QList<Photo> getPhotos() const { return m_photos; }
    QList<Photo>& getPhotos() { return m_photos; }

    void setName(const QString& name) { m_name = name; }
    void addSubAlbum(Album* album);
    void removeSubAlbum(Album* album);
    void addPhoto(const Photo& photo);
    void removePhoto(const Photo& photo);
    void removePhotoAt(int index);
    QList<Photo> getAllPhotosRecursive() const;

    Album* getParent() const { return m_parent; }
    void setParent(Album* parent) { m_parent = parent; }

private:
    QString m_name;
    Album* m_parent = nullptr;
    QList<Album*> m_subAlbums;
    QList<Photo> m_photos;
};

#endif // ALBUM_H
