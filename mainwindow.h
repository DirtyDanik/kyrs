#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QListWidget>
#include <QListWidgetItem>
#include "album.h"
#include "photo.h"
#include <QLabel>
#include "user.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onAddAlbum();
    void toggleTheme();
    void onAddPhoto();
    void onEditPhoto();
    void onDeleteItem();
    void onSearch();
    void onExport();
    void onImport();
    void onTimeline();
    void onSave();
    void onLoadFromJson();
    void onSwitchUser();
    void onAlbumSelected(QTreeWidgetItem* item, int column);
    void onPhotoSelected(QListWidgetItem* item);
    void viewFullPhoto();

private:
    void saveToJson();      // сохранить все данные
    void loadFromJson();    // загрузить все данные
    void loadAlbumsFromJson(const QJsonArray& albumsArray, QList<Album*>& albums);
    void saveAlbumsToJson(QJsonArray& albumsArray, const QList<Album*>& albums);
    void updateAlbumsTree();
    void updatePhotosList();
    bool tryLoadFromJson();
    void autoSaveToJson();
    bool m_isDarkTheme = false;
    void applyTheme(bool dark);
    void saveThemeToFile();
    void loadThemeFromFile();
    void saveThemeToJson();
    void loadThemeFromJson();
    void exportAlbum(Album* album, const QString& path);
    Album* importAlbum(const QString& path);
    void showMessage(const QString& msg);
    void updateUIForUser();
    void showLoginDialog();
    void setupUI();

protected:
    void resizeEvent(QResizeEvent* event) override;

    Ui::MainWindow *ui;
    QList<Album*> m_rootAlbums;
    Album* m_currentAlbum;

    User m_currentUser;
    QPushButton* m_btnSwitchUser;

    QTreeWidget* m_treeAlbums;
    QListWidget* m_listPhotos;

    QLabel* m_previewLabel;   // для отображения фото
       QLabel* m_infoLabel;      // для информации о фото
};

#endif // MAINWINDOW_H
