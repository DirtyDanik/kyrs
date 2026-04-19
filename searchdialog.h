#ifndef SEARCHDIALOG_H
#define SEARCHDIALOG_H

#include <QDialog>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidget>
#include <QLabel>
#include "album.h"      // вместо photomanager.h
#include "photo.h"

class SearchDialog : public QDialog
{
    Q_OBJECT

public:
    SearchDialog(const QList<Album*>& albums, QWidget *parent = nullptr);
    ~SearchDialog();

private slots:
    void onSearch();
    void onStrategyChanged(int index);
    void onResultClicked(QListWidgetItem* item);

private:
    void showPhotoInfo(const Photo& photo);

    QComboBox* m_comboStrategy;
    QLineEdit* m_editQuery;
    QPushButton* m_btnSearch;
    QListWidget* m_listResults;
    QLabel* m_lblResultCount;
    QLabel* m_lblPhotoInfo;

    QList<Album*> m_albums;
    QList<Photo> m_lastResults;
};

#endif // SEARCHDIALOG_H
