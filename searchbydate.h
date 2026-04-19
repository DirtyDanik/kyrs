#ifndef SEARCHBYDATE_H
#define SEARCHBYDATE_H

#include "searchstrategy.h"

class SearchByDate : public SearchStrategy
{
public:
    QList<Photo> search(const QList<Photo>& photos, const QString& query) override;
};

#endif // SEARCHBYDATE_H