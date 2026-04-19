#include "logindialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>

LoginDialog::LoginDialog(QWidget* parent)
    : QDialog(parent)
    , m_authenticated(false)
{
    setWindowTitle("Вход в фотоальбом");
    setMinimumSize(300, 250);
    setModal(true);

    setupUsers();

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    QLabel* titleLabel = new QLabel("📸 ЭЛЕКТРОННЫЙ ФОТОАЛЬБОМ");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 14px; font-weight: bold; margin: 10px;");
    mainLayout->addWidget(titleLabel);

    mainLayout->addWidget(new QLabel("Пользователь:"));
    m_comboUsers = new QComboBox();
    for (const User& user : m_users) {
        m_comboUsers->addItem(user.getUsername());
    }
    mainLayout->addWidget(m_comboUsers);

    mainLayout->addWidget(new QLabel("Пароль:"));
    m_editPassword = new QLineEdit();
    m_editPassword->setEchoMode(QLineEdit::Password);
    m_editPassword->setPlaceholderText("Введите пароль");
    mainLayout->addWidget(m_editPassword);

    QHBoxLayout* buttonLayout = new QHBoxLayout();
    m_btnLogin = new QPushButton("Войти");
    m_btnCancel = new QPushButton("Отмена");
    buttonLayout->addWidget(m_btnLogin);
    buttonLayout->addWidget(m_btnCancel);
    mainLayout->addLayout(buttonLayout);

    // Подсказка с паролями
    QLabel* hintLabel = new QLabel(
        "📌 Подсказка:\n"
        "Владелец → пароль: 1337\n"
        "Гость → пароль: 123"
    );
    hintLabel->setStyleSheet("color: gray; font-size: 10px;");
    hintLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(hintLabel);

    connect(m_btnLogin, &QPushButton::clicked, this, &LoginDialog::onLogin);
    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);
}

void LoginDialog::setupUsers()
{
    m_users.clear();
    m_users.append(User("Владелец", "1337", true));
    m_users.append(User("Гость", "123", false));
}

void LoginDialog::onLogin()
{
    int index = m_comboUsers->currentIndex();
    User selectedUser = m_users[index];

    QString enteredPassword = m_editPassword->text();
    QString correctPassword = selectedUser.getPassword();

    if (enteredPassword == correctPassword) {
        m_selectedUser = selectedUser;
        m_authenticated = true;
        accept();
    } else {
        QMessageBox::warning(this, "Ошибка",
            QString("Неверный пароль!\n\n"
                    "Пользователь: %1\n"
                    "Правильный пароль: %2\n\n"
                    "Владелец: 1337\n"
                    "Гость: 123")
            .arg(selectedUser.getUsername())
            .arg(correctPassword));
        m_editPassword->clear();
    }
}
