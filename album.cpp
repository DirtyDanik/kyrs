#include "album.h"

Album::Album()
    : m_name("")
    , m_parent(nullptr)
{
}

Album::Album(const QString& name)
    : m_name(name)
    , m_parent(nullptr)
{
}

void Album::addSubAlbum(Album* album)
{
    if (album && !m_subAlbums.contains(album)) {
        m_subAlbums.append(album);
        album->setParent(this);
    }
}

void Album::removeSubAlbum(Album* album)
{
    m_subAlbums.removeAll(album);
    if (album) {
        album->setParent(nullptr);
    }
}

void Album::addPhoto(const Photo& photo)
{
    m_photos.append(photo);
}

void Album::removePhoto(const Photo& photo)
{
    for (int i = 0; i < m_photos.size(); ++i) {
        if (m_photos[i].getFilePath() == photo.getFilePath()) {
            m_photos.removeAt(i);
            break;
        }
    }
}

void Album::removePhotoAt(int index)
{
    if (index >= 0 && index < m_photos.size()) {
        m_photos.removeAt(index);
    }
}

QList<Photo> Album::getAllPhotosRecursive() const
{
    QList<Photo> allPhotos = m_photos;

    for (Album* child : m_subAlbums) {
        allPhotos.append(child->getAllPhotosRecursive());
    }

    return allPhotos;
}

Album::~Album()
{
    for (Album* child : m_subAlbums) {
        delete child;
    }
    m_subAlbums.clear();
}
