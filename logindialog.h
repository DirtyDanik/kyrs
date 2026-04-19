#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "user.h"

class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    LoginDialog(QWidget* parent = nullptr);

    User getSelectedUser() const { return m_selectedUser; }
    bool isAuthenticated() const { return m_authenticated; }

private slots:
    void onLogin();

private:
    void setupUsers();

    QComboBox* m_comboUsers;
    QLineEdit* m_editPassword;
    QPushButton* m_btnLogin;
    QPushButton* m_btnCancel;

    QList<User> m_users;
    User m_selectedUser;
    bool m_authenticated;
};

#endif // LOGINDIALOG_H
