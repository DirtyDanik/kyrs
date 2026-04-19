#include "tag.h"

// Конструктор по умолчанию
Tag::Tag()
    : m_name("")
    , m_color(Qt::gray)
{
}

// Конструктор только с именем
Tag::Tag(const QString& name)
    : m_name(name)
    , m_color(Qt::gray)
{
}

// Конструктор с именем и цветом
Tag::Tag(const QString& name, const QColor& color)
    : m_name(name)
    , m_color(color)
{
}
