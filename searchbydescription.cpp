#include "searchbydescription.h"

QList<Photo> SearchByDescription::search(const QList<Photo>& photos, const QString& query)
{
    QList<Photo> results;
    
    for (const Photo& photo : photos) {
        if (photo.getDescription().contains(query, Qt::CaseInsensitive)) {
            results.append(photo);
        }
    }
    return results;
}