#include "searchbytag.h"

QList<Photo> SearchByTag::search(const QList<Photo>& photos, const QString& query)
{
    QList<Photo> results;
    
    if (query.isEmpty()) {
        return results;
    }
    
    Tag searchTag(query);
    
    for (const Photo& photo : photos) {
        if (photo.hasTag(searchTag)) {
            results.append(photo);
        }
    }
    
    return results;
}