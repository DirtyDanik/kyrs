#ifndef SEARCHBYTAG_H
#define SEARCHBYTAG_H

#include "searchstrategy.h"

class SearchByTag : public SearchStrategy
{
public:
    QList<Photo> search(const QList<Photo>& photos, const QString& query) override;
};

#endif // SEARCHBYTAG_H