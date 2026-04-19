#ifndef SEARCHBYDESCRIPTION_H
#define SEARCHBYDESCRIPTION_H

#include "searchstrategy.h"

class SearchByDescription : public SearchStrategy
{
public:
    QList<Photo> search(const QList<Photo>& photos, const QString& query) override;
};

#endif // SEARCHBYDESCRIPTION_H
