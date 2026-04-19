#include "searchbydate.h"
#include <QDate>

QList<Photo> SearchByDate::search(const QList<Photo>& photos, const QString& query)
{
    QList<Photo> results;
    
    if (query.isEmpty()) {
        return results;
    }
    
    // Поддерживаем форматы: ГГГГ-ММ-ДД или ДД.ММ.ГГГГ
    QDate searchDate = QDate::fromString(query, "yyyy-MM-dd");
    if (!searchDate.isValid()) {
        searchDate = QDate::fromString(query, "dd.MM.yyyy");
    }
    
    if (!searchDate.isValid()) {
        return results;
    }
    
    for (const Photo& photo : photos) {
        if (photo.getDateAdded().date() == searchDate) {
            results.append(photo);
        }
    }
    
    return results;
}