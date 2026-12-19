#include "Settings.h"

#include <QSettings>

static QSettings store()
{
    return QSettings(QStringLiteral("ArctosWebLabs"), QStringLiteral("arctosconsole"));
}

Settings::Settings(QObject *parent)
    : QObject(parent)
{
    QSettings settings(QStringLiteral("ArctosWebLabs"), QStringLiteral("arctosconsole"));
    m_fontFamily = settings.value(QStringLiteral("fontFamily"), m_fontFamily).toString();
    m_fontPixelSize = settings.value(QStringLiteral("fontPixelSize"), m_fontPixelSize).toInt();
    m_historyLines = settings.value(QStringLiteral("historyLines"), m_historyLines).toInt();
    m_foreground = settings.value(QStringLiteral("foreground"), QColor(255, 255, 255)).value<QColor>();
    m_background = settings.value(QStringLiteral("background"), QColor(26, 27, 38)).value<QColor>();
}

QString Settings::fontFamily() const { return m_fontFamily; }
int Settings::fontPixelSize() const { return m_fontPixelSize; }
int Settings::historyLines() const { return m_historyLines; }
QColor Settings::foreground() const { return m_foreground; }
QColor Settings::background() const { return m_background; }

void Settings::setFontFamily(const QString &family)
{
    if (m_fontFamily == family)
        return;
    m_fontFamily = family;
    store().setValue(QStringLiteral("fontFamily"), family);
    emit settingsChanged();
}

void Settings::setFontPixelSize(int size)
{
    if (m_fontPixelSize == size)
        return;
    m_fontPixelSize = size;
    store().setValue(QStringLiteral("fontPixelSize"), size);
    emit settingsChanged();
}

void Settings::setHistoryLines(int lines)
{
    if (m_historyLines == lines)
        return;
    m_historyLines = lines;
    store().setValue(QStringLiteral("historyLines"), lines);
    emit settingsChanged();
}

void Settings::setForeground(const QColor &color)
{
    if (m_foreground == color)
        return;
    m_foreground = color;
    store().setValue(QStringLiteral("foreground"), color);
    emit settingsChanged();
}

void Settings::setBackground(const QColor &color)
{
    if (m_background == color)
        return;
    m_background = color;
    store().setValue(QStringLiteral("background"), color);
    emit settingsChanged();
}

QFont Settings::font() const
{
    QFont font(m_fontFamily);
    font.setPixelSize(m_fontPixelSize);
    return font;
}