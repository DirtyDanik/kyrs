#ifndef USER_H
#define USER_H

#include <QString>

class User
{
public:
    User();
    User(const QString& username, const QString& password, bool isAdmin);

    QString getUsername() const { return m_username; }
    QString getPassword() const { return m_password; }
    bool isAdmin() const { return m_isAdmin; }

    void setUsername(const QString& name) { m_username = name; }
    void setPassword(const QString& pass) { m_password = pass; }
    void setAdmin(bool isAdmin) { m_isAdmin = isAdmin; }

private:
    QString m_username;
    QString m_password;
    bool m_isAdmin;
};

#endif // USER_H
