#include "user.h"

User::User()
    : m_username("")
    , m_password("")
    , m_isAdmin(false)
{
}

User::User(const QString& username, const QString& password, bool isAdmin)
    : m_username(username)
    , m_password(password)
    , m_isAdmin(isAdmin)
{
}
