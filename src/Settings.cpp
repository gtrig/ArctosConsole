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
    if (m_shell.isEmpty())
        m_shell = settings.value(QStringLiteral("shell"), QStringLiteral("/bin/zsh")).toString();
    m_backgroundMode = settings.value(QStringLiteral("backgroundMode"), m_backgroundMode).toString();
    m_backgroundImage = settings.value(QStringLiteral("backgroundImage"), m_backgroundImage).toString();
    m_backgroundOpacity = settings.value(QStringLiteral("backgroundOpacity"), m_backgroundOpacity).toInt();
    m_drawerSizeMode = settings.value(QStringLiteral("drawerSizeMode"), m_drawerSizeMode).toString();
    m_drawerFixedHeight = settings.value(QStringLiteral("drawerFixedHeight"), m_drawerFixedHeight).toInt();
    m_drawerPercentHeight = settings.value(QStringLiteral("drawerPercentHeight"), m_drawerPercentHeight).toInt();
    m_drawerFixedWidth = settings.value(QStringLiteral("drawerFixedWidth"), m_drawerFixedWidth).toInt();
    m_drawerPercentWidth = settings.value(QStringLiteral("drawerPercentWidth"), m_drawerPercentWidth).toInt();
    m_foreground = settings.value(QStringLiteral("foreground"), QColor(255, 255, 255)).value<QColor>();
    m_background = settings.value(QStringLiteral("background"), QColor(26, 27, 38)).value<QColor>();
}

QString Settings::fontFamily() const { return m_fontFamily; }
int Settings::fontPixelSize() const { return m_fontPixelSize; }
int Settings::historyLines() const { return m_historyLines; }
QString Settings::shell() const { return m_shell; }
QString Settings::backgroundMode() const { return m_backgroundMode; }
QString Settings::backgroundImage() const { return m_backgroundImage; }
int Settings::backgroundOpacity() const { return m_backgroundOpacity; }
QString Settings::drawerSizeMode() const { return m_drawerSizeMode; }
int Settings::drawerFixedHeight() const { return m_drawerFixedHeight; }
int Settings::drawerPercentHeight() const { return m_drawerPercentHeight; }
int Settings::drawerFixedWidth() const { return m_drawerFixedWidth; }
int Settings::drawerPercentWidth() const { return m_drawerPercentWidth; }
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

void Settings::setShell(const QString &shell)
{
    if (m_shell == shell)
        return;
    m_shell = shell;
    store().setValue(QStringLiteral("shell"), shell);
    emit settingsChanged();
}

void Settings::setBackgroundMode(const QString &mode)
{
    if (m_backgroundMode == mode)
        return;
    m_backgroundMode = mode;
    store().setValue(QStringLiteral("backgroundMode"), mode);
    emit settingsChanged();
}

void Settings::setBackgroundImage(const QString &image)
{
    if (m_backgroundImage == image)
        return;
    m_backgroundImage = image;
    store().setValue(QStringLiteral("backgroundImage"), image);
    emit settingsChanged();
}

void Settings::setBackgroundOpacity(int opacity)
{
    if (m_backgroundOpacity == opacity)
        return;
    m_backgroundOpacity = qBound(0, opacity, 100);
    store().setValue(QStringLiteral("backgroundOpacity"), m_backgroundOpacity);
    emit settingsChanged();
}

void Settings::setDrawerSizeMode(const QString &mode)
{
    if (m_drawerSizeMode == mode)
        return;
    m_drawerSizeMode = mode;
    store().setValue(QStringLiteral("drawerSizeMode"), mode);
    emit settingsChanged();
}

void Settings::setDrawerFixedHeight(int height)
{
    if (m_drawerFixedHeight == height)
        return;
    m_drawerFixedHeight = height;
    store().setValue(QStringLiteral("drawerFixedHeight"), height);
    emit settingsChanged();
}

void Settings::setDrawerPercentHeight(int percent)
{
    if (m_drawerPercentHeight == percent)
        return;
    m_drawerPercentHeight = percent;
    store().setValue(QStringLiteral("drawerPercentHeight"), percent);
    emit settingsChanged();
}

void Settings::setDrawerFixedWidth(int width)
{
    if (m_drawerFixedWidth == width)
        return;
    m_drawerFixedWidth = width;
    store().setValue(QStringLiteral("drawerFixedWidth"), width);
    emit settingsChanged();
}

void Settings::setDrawerPercentWidth(int percent)
{
    if (m_drawerPercentWidth == percent)
        return;
    m_drawerPercentWidth = percent;
    store().setValue(QStringLiteral("drawerPercentWidth"), percent);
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