#ifndef SEARCHSTRATEGY_H
#define SEARCHSTRATEGY_H

#include <QList>
#include "photo.h"

// Абстрактный класс - интерфейс для всех стратегий поиска
class SearchStrategy
{
public:
    virtual ~SearchStrategy() = default;

    // Основной метод поиска
    virtual QList<Photo> search(const QList<Photo>& photos, const QString& query) = 0;
};

#endif // SEARCHSTRATEGY_H
