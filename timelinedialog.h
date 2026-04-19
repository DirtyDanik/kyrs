#ifndef TIMELINEDIALOG_H
#define TIMELINEDIALOG_H

#include <QDialog>
#include <QListWidget>
#include <QLabel>
#include "album.h"

class TimelineDialog : public QDialog
{
    Q_OBJECT

public:
    TimelineDialog(const QList<Album*>& albums, QWidget *parent = nullptr);
    ~TimelineDialog();

private slots:
    void onPhotoSelected(QListWidgetItem* item);

private:
    void buildTimeline();
    void showPhotoInfo(const Photo& photo);
    
    QListWidget* m_listTimeline;
    QLabel* m_lblInfo;
    QList<Album*> m_albums;
    QList<Photo> m_allPhotos;
};

#endif // TIMELINEDIALOG_H