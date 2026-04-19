#ifndef PHOTO_H
#define PHOTO_H

#include <QString>
#include <QDateTime>
#include <QList>
#include "tag.h"

class Photo
{
public:
    Photo();
    Photo(const QString& filePath, const QString& description, const QDateTime& dateAdded);

    QString getFilePath() const { return m_filePath; }
    QString getDescription() const { return m_description; }
    QDateTime getDateAdded() const { return m_dateAdded; }
    QList<Tag> getTags() const { return m_tags; }

    void setFilePath(const QString& path) { m_filePath = path; }
    void setDescription(const QString& desc) { m_description = desc; }
    void setDateAdded(const QDateTime& date) { m_dateAdded = date; }
    void setTags(const QList<Tag>& tags) { m_tags = tags; }

    void addTag(const Tag& tag);
    void removeTag(const Tag& tag);
    bool hasTag(const Tag& tag) const;

    bool operator==(const Photo& other) const {
        return m_filePath == other.m_filePath;
    }

private:
    QString m_filePath;
    QString m_description;
    QDateTime m_dateAdded;
    QList<Tag> m_tags;
};

#endif // PHOTO_H
