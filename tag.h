#ifndef TAG_H
#define TAG_H

#include <QString>
#include <QColor>      // ДОБАВИТЬ ЭТУ СТРОКУ!

class Tag
{
public:
    Tag();
    Tag(const QString& name);                    // конструктор только с именем
    Tag(const QString& name, const QColor& color);  // конструктор с именем и цветом

    QString getName() const { return m_name; }
    QColor getColor() const { return m_color; }

    void setName(const QString& name) { m_name = name; }
    void setColor(const QColor& color) { m_color = color; }

    bool operator==(const Tag& other) const {
        return m_name == other.m_name;
    }

private:
    QString m_name;
    QColor m_color;
};

#endif // TAG_H
