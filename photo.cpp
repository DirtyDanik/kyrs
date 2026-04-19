#include "photo.h"

Photo::Photo()
    : m_filePath("")
    , m_description("")
    , m_dateAdded(QDateTime::currentDateTime())
{
}

Photo::Photo(const QString& filePath, const QString& description, const QDateTime& dateAdded)
    : m_filePath(filePath)
    , m_description(description)
    , m_dateAdded(dateAdded)
{
}

void Photo::addTag(const Tag& tag)
{
    if (!hasTag(tag)) {
        m_tags.append(tag);
    }
}

void Photo::removeTag(const Tag& tag)
{
    for (int i = 0; i < m_tags.size(); ++i) {
        if (m_tags[i].getName() == tag.getName()) {
            m_tags.removeAt(i);
            break;
        }
    }
}

bool Photo::hasTag(const Tag& tag) const
{
    for (const Tag& t : m_tags) {
        if (t.getName() == tag.getName()) {
            return true;
        }
    }
    return false;
}
