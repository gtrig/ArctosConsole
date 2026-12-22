#include "Settings.h"

#include <QCoreApplication>
#include <QDir>
#include <QFontDatabase>
#include <QKeySequence>
#include <QRawFont>
#include <QSettings>
#include <QStringList>

static QSettings store()
{
    return QSettings(QStringLiteral("ArctosWebLabs"), QStringLiteral("arctosconsole"));
}

static QString canonicalizeShortcut(const QString &shortcut);

static int clampPercent(int percent)
{
    return qBound(10, percent, 100);
}

static int clampFixed(int value)
{
    return qMax(200, value);
}

static QString normalizeBackgroundEffect(const QString &effect)
{
    static const QStringList allowed = {
        QStringLiteral("none"),
        QStringLiteral("frosted"),
        QStringLiteral("clear"),
        QStringLiteral("refraction"),
        QStringLiteral("ripple"),
        QStringLiteral("grain"),
        QStringLiteral("vignette"),
        QStringLiteral("chromatic"),
        QStringLiteral("scanlines"),
    };
    return allowed.contains(effect) ? effect : QStringLiteral("none");
}

void Settings::loadBundledFonts()
{
    QStringList dirs = {
        QCoreApplication::applicationDirPath() + QStringLiteral("/fonts"),
        QCoreApplication::applicationDirPath() + QStringLiteral("/../fonts"),
        QStringLiteral("/usr/share/arctosconsole/fonts"),
        QDir::homePath() + QStringLiteral("/.local/share/fonts/ArctosConsole"),
    };
    for (const QString &dirPath : dirs) {
        const QDir dir(dirPath);
        const QStringList files = dir.entryList({QStringLiteral("*.ttf"), QStringLiteral("*.otf")}, QDir::Files);
        for (const QString &file : files)
            QFontDatabase::addApplicationFont(dir.filePath(file));
    }
}

static bool fontHasPowerline(const QString &family)
{
    QFont font(family);
    font.setPixelSize(14);
    return QRawFont::fromFont(font).supportsCharacter(0xE0B0);
}

QStringList Settings::collectFontFamilies() const
{
    QStringList families;
    const QStringList preferred = {
        QStringLiteral("MesloLGS NF"),
        QStringLiteral("MesloLGS Nerd Font"),
        QStringLiteral("Ubuntu Mono"),
        QStringLiteral("Ubuntu Sans Mono"),
        QStringLiteral("DejaVu Sans Mono"),
        QStringLiteral("Noto Sans Mono"),
        QStringLiteral("Noto Sans Mono CJK SC"),
        QStringLiteral("Liberation Mono"),
        QStringLiteral("FreeMono"),
        QStringLiteral("Noto Mono"),
        QStringLiteral("Courier New"),
        QStringLiteral("Monospace"),
    };

    const QStringList installed = QFontDatabase::families();
    auto addFamily = [&](const QString &family) {
        if (family.isEmpty() || families.contains(family))
            return;
        if (!installed.contains(family) && family != QLatin1String("Monospace"))
            return;
        families.append(family);
    };

    for (const QString &family : preferred)
        addFamily(family);

    for (const QString &family : installed) {
        const bool mono = QFontDatabase::isFixedPitch(family)
            || family.contains(QLatin1String("Mono"), Qt::CaseInsensitive)
            || family.contains(QLatin1String("Nerd"), Qt::CaseInsensitive)
            || family.contains(QLatin1String("Powerline"), Qt::CaseInsensitive)
            || family.contains(QLatin1String("Code"), Qt::CaseInsensitive)
            || family.contains(QLatin1String("Console"), Qt::CaseInsensitive);
        if (mono)
            addFamily(family);
    }
    return families;
}

Settings::Settings(QObject *parent)
    : QObject(parent)
{
    m_fontFamilies = collectFontFamilies();

    QSettings settings(QStringLiteral("ArctosWebLabs"), QStringLiteral("arctosconsole"));
    m_fontFamily = settings.value(QStringLiteral("fontFamily"), m_fontFamily).toString();
    if (!m_fontFamilies.contains(m_fontFamily) && !m_fontFamilies.isEmpty())
        m_fontFamily = m_fontFamilies.first();
    // Powerlevel10k/zsh prompts need Powerline or Nerd glyphs. Prefer a bundled
    // face when the saved family cannot draw those separators.
    if (!fontHasPowerline(m_fontFamily) && m_fontFamilies.contains(QStringLiteral("MesloLGS NF"))) {
        m_fontFamily = QStringLiteral("MesloLGS NF");
        settings.setValue(QStringLiteral("fontFamily"), m_fontFamily);
    }
    m_fontPixelSize = settings.value(QStringLiteral("fontPixelSize"), m_fontPixelSize).toInt();
    m_historyLines = settings.value(QStringLiteral("historyLines"), m_historyLines).toInt();
    if (m_shell.isEmpty())
        m_shell = settings.value(QStringLiteral("shell"), QStringLiteral("/bin/zsh")).toString();
    m_backgroundMode = settings.value(QStringLiteral("backgroundMode"), m_backgroundMode).toString();
    m_backgroundImage = settings.value(QStringLiteral("backgroundImage"), m_backgroundImage).toString();
    m_backgroundOpacity = settings.value(QStringLiteral("backgroundOpacity"), m_backgroundOpacity).toInt();
    m_backgroundEffect = normalizeBackgroundEffect(
        settings.value(QStringLiteral("backgroundEffect"), m_backgroundEffect).toString());
    m_backgroundEffectStrength = qBound(0, settings.value(QStringLiteral("backgroundEffectStrength"), m_backgroundEffectStrength).toInt(), 100);
    m_drawerSizeMode = settings.value(QStringLiteral("drawerSizeMode"), m_drawerSizeMode).toString();
    if (m_drawerSizeMode != QLatin1String("percent"))
        m_drawerSizeMode = QStringLiteral("fixed");
    m_drawerFixedHeight = clampFixed(settings.value(QStringLiteral("drawerFixedHeight"), m_drawerFixedHeight).toInt());
    m_drawerPercentHeight = clampPercent(settings.value(QStringLiteral("drawerPercentHeight"), m_drawerPercentHeight).toInt());
    m_drawerFixedWidth = clampFixed(settings.value(QStringLiteral("drawerFixedWidth"), m_drawerFixedWidth).toInt());
    m_drawerPercentWidth = clampPercent(settings.value(QStringLiteral("drawerPercentWidth"), m_drawerPercentWidth).toInt());
    m_toggleShortcut = settings.value(QStringLiteral("toggleShortcut"), m_toggleShortcut).toString();
    m_focusLeftShortcut = settings.value(QStringLiteral("focusLeftShortcut"), m_focusLeftShortcut).toString();
    m_focusRightShortcut = settings.value(QStringLiteral("focusRightShortcut"), m_focusRightShortcut).toString();
    m_focusUpShortcut = settings.value(QStringLiteral("focusUpShortcut"), m_focusUpShortcut).toString();
    m_focusDownShortcut = settings.value(QStringLiteral("focusDownShortcut"), m_focusDownShortcut).toString();
    m_tabLeftShortcut = settings.value(QStringLiteral("tabLeftShortcut"), m_tabLeftShortcut).toString();
    m_tabRightShortcut = settings.value(QStringLiteral("tabRightShortcut"), m_tabRightShortcut).toString();
    m_newTabShortcut = settings.value(QStringLiteral("newTabShortcut"), m_newTabShortcut).toString();
    m_closeTabShortcut = settings.value(QStringLiteral("closeTabShortcut"), m_closeTabShortcut).toString();
    m_tabPageUpShortcut = canonicalizeShortcut(
        settings.value(QStringLiteral("tabPageUpShortcut"), m_tabPageUpShortcut).toString());
    m_tabPageDownShortcut = canonicalizeShortcut(
        settings.value(QStringLiteral("tabPageDownShortcut"), m_tabPageDownShortcut).toString());
    m_copyShortcut = settings.value(QStringLiteral("copyShortcut"), m_copyShortcut).toString();
    m_pasteShortcut = settings.value(QStringLiteral("pasteShortcut"), m_pasteShortcut).toString();
    m_pasteInsertShortcut = settings.value(QStringLiteral("pasteInsertShortcut"), m_pasteInsertShortcut).toString();
    m_copyInsertShortcut = settings.value(QStringLiteral("copyInsertShortcut"), m_copyInsertShortcut).toString();
    m_newTabShiftShortcut = settings.value(QStringLiteral("newTabShiftShortcut"), m_newTabShiftShortcut).toString();
    m_closePaneShortcut = settings.value(QStringLiteral("closePaneShortcut"), m_closePaneShortcut).toString();
    // Migrate the old defaults: Ctrl+W was bound to closeTab and
    // Ctrl+Shift+W to closePane. Ctrl+W should close the active pane,
    // so swap the two stored values when they are the old pair.
    if (m_closeTabShortcut == QLatin1String("Ctrl+W") && m_closePaneShortcut == QLatin1String("Ctrl+Shift+W")) {
        m_closeTabShortcut = QLatin1String("Ctrl+Shift+W");
        m_closePaneShortcut = QLatin1String("Ctrl+W");
        settings.setValue(QStringLiteral("closeTabShortcut"), m_closeTabShortcut);
        settings.setValue(QStringLiteral("closePaneShortcut"), m_closePaneShortcut);
    }
    m_splitVerticalShortcut = settings.value(QStringLiteral("splitVerticalShortcut"), m_splitVerticalShortcut).toString();
    m_splitHorizontalShortcut = settings.value(QStringLiteral("splitHorizontalShortcut"), m_splitHorizontalShortcut).toString();
    m_nextPaneShortcut = settings.value(QStringLiteral("nextPaneShortcut"), m_nextPaneShortcut).toString();
    m_previousPaneShortcut = settings.value(QStringLiteral("previousPaneShortcut"), m_previousPaneShortcut).toString();
    m_resizeLeftShortcut = settings.value(QStringLiteral("resizeLeftShortcut"), m_resizeLeftShortcut).toString();
    m_resizeRightShortcut = settings.value(QStringLiteral("resizeRightShortcut"), m_resizeRightShortcut).toString();
    m_resizeUpShortcut = settings.value(QStringLiteral("resizeUpShortcut"), m_resizeUpShortcut).toString();
    m_resizeDownShortcut = settings.value(QStringLiteral("resizeDownShortcut"), m_resizeDownShortcut).toString();
    m_fontIncreaseShortcut = canonicalizeShortcut(
        settings.value(QStringLiteral("fontIncreaseShortcut"), m_fontIncreaseShortcut).toString());
    m_fontDecreaseShortcut = canonicalizeShortcut(
        settings.value(QStringLiteral("fontDecreaseShortcut"), m_fontDecreaseShortcut).toString());
    m_fontResetShortcut = settings.value(QStringLiteral("fontResetShortcut"), m_fontResetShortcut).toString();
    m_resetPaneShortcut = settings.value(QStringLiteral("resetPaneShortcut"), m_resetPaneShortcut).toString();
    m_resetAllShortcut = settings.value(QStringLiteral("resetAllShortcut"), m_resetAllShortcut).toString();
    m_paneFocusWrap = settings.value(QStringLiteral("paneFocusWrap"), m_paneFocusWrap).toBool();
    m_dividerDoubleClickEnabled = settings.value(QStringLiteral("dividerDoubleClickEnabled"), m_dividerDoubleClickEnabled).toBool();
    m_logging = settings.value(QStringLiteral("logging"), false).toBool();
    m_foreground = settings.value(QStringLiteral("foreground"), QColor(255, 255, 255)).value<QColor>();
    m_background = settings.value(QStringLiteral("background"), QColor(26, 27, 38)).value<QColor>();
    m_windowBorderColor = settings.value(QStringLiteral("windowBorderColor"), QColor(49, 50, 68)).value<QColor>();
    m_windowBorderWidth = qBound(0, settings.value(QStringLiteral("windowBorderWidth"), m_windowBorderWidth).toInt(), 8);
    m_windowBorderEnabled = settings.value(QStringLiteral("windowBorderEnabled"), m_windowBorderEnabled).toBool();
}

QString Settings::fontFamily() const { return m_fontFamily; }
int Settings::fontPixelSize() const { return m_fontPixelSize; }
int Settings::historyLines() const { return m_historyLines; }
QString Settings::shell() const { return m_shell; }
QString Settings::backgroundMode() const { return m_backgroundMode; }
QString Settings::backgroundImage() const { return m_backgroundImage; }
int Settings::backgroundOpacity() const { return m_backgroundOpacity; }
QString Settings::backgroundEffect() const { return m_backgroundEffect; }
int Settings::backgroundEffectStrength() const { return m_backgroundEffectStrength; }
QString Settings::drawerSizeMode() const { return m_drawerSizeMode; }
int Settings::drawerFixedHeight() const { return m_drawerFixedHeight; }
int Settings::drawerPercentHeight() const { return m_drawerPercentHeight; }
int Settings::drawerFixedWidth() const { return m_drawerFixedWidth; }
int Settings::drawerPercentWidth() const { return m_drawerPercentWidth; }
QString Settings::toggleShortcut() const { return m_toggleShortcut; }
QString Settings::focusLeftShortcut() const { return m_focusLeftShortcut; }
QString Settings::focusRightShortcut() const { return m_focusRightShortcut; }
QString Settings::focusUpShortcut() const { return m_focusUpShortcut; }
QString Settings::focusDownShortcut() const { return m_focusDownShortcut; }
QString Settings::tabLeftShortcut() const { return m_tabLeftShortcut; }
QString Settings::tabRightShortcut() const { return m_tabRightShortcut; }
QString Settings::newTabShortcut() const { return m_newTabShortcut; }
QString Settings::closeTabShortcut() const { return m_closeTabShortcut; }
QString Settings::tabPageUpShortcut() const { return m_tabPageUpShortcut; }
QString Settings::tabPageDownShortcut() const { return m_tabPageDownShortcut; }
QString Settings::copyShortcut() const { return m_copyShortcut; }
QString Settings::pasteShortcut() const { return m_pasteShortcut; }
QString Settings::pasteInsertShortcut() const { return m_pasteInsertShortcut; }
QString Settings::copyInsertShortcut() const { return m_copyInsertShortcut; }
QString Settings::newTabShiftShortcut() const { return m_newTabShiftShortcut; }
QString Settings::closePaneShortcut() const { return m_closePaneShortcut; }
QString Settings::splitVerticalShortcut() const { return m_splitVerticalShortcut; }
QString Settings::splitHorizontalShortcut() const { return m_splitHorizontalShortcut; }
QString Settings::nextPaneShortcut() const { return m_nextPaneShortcut; }
QString Settings::previousPaneShortcut() const { return m_previousPaneShortcut; }
QString Settings::resizeLeftShortcut() const { return m_resizeLeftShortcut; }
QString Settings::resizeRightShortcut() const { return m_resizeRightShortcut; }
QString Settings::resizeUpShortcut() const { return m_resizeUpShortcut; }
QString Settings::resizeDownShortcut() const { return m_resizeDownShortcut; }
QString Settings::fontIncreaseShortcut() const { return m_fontIncreaseShortcut; }
QString Settings::fontDecreaseShortcut() const { return m_fontDecreaseShortcut; }
QString Settings::fontResetShortcut() const { return m_fontResetShortcut; }
QString Settings::resetPaneShortcut() const { return m_resetPaneShortcut; }
QString Settings::resetAllShortcut() const { return m_resetAllShortcut; }
bool Settings::paneFocusWrap() const { return m_paneFocusWrap; }
bool Settings::dividerDoubleClickEnabled() const { return m_dividerDoubleClickEnabled; }
bool Settings::logging() const { return m_logging; }
QColor Settings::foreground() const { return m_foreground; }
QColor Settings::background() const { return m_background; }
QColor Settings::windowBorderColor() const { return m_windowBorderColor; }
int Settings::windowBorderWidth() const { return m_windowBorderWidth; }
bool Settings::windowBorderEnabled() const { return m_windowBorderEnabled; }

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
    opacity = qBound(0, opacity, 100);
    if (m_backgroundOpacity == opacity)
        return;
    m_backgroundOpacity = opacity;
    store().setValue(QStringLiteral("backgroundOpacity"), m_backgroundOpacity);
    emit settingsChanged();
}

void Settings::setBackgroundEffect(const QString &effect)
{
    const QString next = normalizeBackgroundEffect(effect);
    if (m_backgroundEffect == next)
        return;
    m_backgroundEffect = next;
    store().setValue(QStringLiteral("backgroundEffect"), m_backgroundEffect);
    emit settingsChanged();
}

void Settings::setBackgroundEffectStrength(int strength)
{
    strength = qBound(0, strength, 100);
    if (m_backgroundEffectStrength == strength)
        return;
    m_backgroundEffectStrength = strength;
    store().setValue(QStringLiteral("backgroundEffectStrength"), m_backgroundEffectStrength);
    emit settingsChanged();
}

void Settings::setDrawerSizeMode(const QString &mode)
{
    const QString next = mode == QLatin1String("percent") ? QStringLiteral("percent")
                                                         : QStringLiteral("fixed");
    if (m_drawerSizeMode == next)
        return;
    m_drawerSizeMode = next;
    store().setValue(QStringLiteral("drawerSizeMode"), m_drawerSizeMode);
    emit settingsChanged();
}

void Settings::setDrawerFixedHeight(int height)
{
    height = clampFixed(height);
    if (m_drawerFixedHeight == height)
        return;
    m_drawerFixedHeight = height;
    store().setValue(QStringLiteral("drawerFixedHeight"), height);
    emit settingsChanged();
}

void Settings::setDrawerPercentHeight(int percent)
{
    percent = clampPercent(percent);
    if (m_drawerPercentHeight == percent)
        return;
    m_drawerPercentHeight = percent;
    store().setValue(QStringLiteral("drawerPercentHeight"), percent);
    emit settingsChanged();
}

void Settings::setDrawerFixedWidth(int width)
{
    width = clampFixed(width);
    if (m_drawerFixedWidth == width)
        return;
    m_drawerFixedWidth = width;
    store().setValue(QStringLiteral("drawerFixedWidth"), width);
    emit settingsChanged();
}

void Settings::setDrawerPercentWidth(int percent)
{
    percent = clampPercent(percent);
    if (m_drawerPercentWidth == percent)
        return;
    m_drawerPercentWidth = percent;
    store().setValue(QStringLiteral("drawerPercentWidth"), percent);
    emit settingsChanged();
}

void Settings::setLogging(bool enabled)
{
    if (m_logging == enabled)
        return;
    m_logging = enabled;
    store().setValue(QStringLiteral("logging"), m_logging);
    emit settingsChanged();
}

static QString canonicalizeShortcut(const QString &shortcut)
{
    // QKeySequence only parses portable forms: "PgUp"/"PgDn" for PageUp/Down,
    // "++" for Plus, "-" for Minus, "=" for Equal. Word forms (PageUp, Plus,
    // Minus) parse to Key_unknown, so translate them before parsing. Use
    // substring replacement (not split on '+') so "++" survives.
    QString result = shortcut.trimmed();
    result.replace(QLatin1String("PageUp"), QLatin1String("PgUp"));
    result.replace(QLatin1String("PageDown"), QLatin1String("PgDn"));
    result.replace(QLatin1String("+Plus"), QLatin1String("++"));
    result.replace(QLatin1String("+Minus"), QLatin1String("+-"));
    result.replace(QLatin1String("PgDown"), QLatin1String("PgDn"));
    result.replace(QLatin1String("+Equal"), QLatin1String("+="));
    result.replace(QLatin1String("+Insert"), QLatin1String("+Ins"));
    result.replace(QLatin1String("Insert"), QLatin1String("Ins"));
    if (result == QLatin1String("Ctrl-"))
        result = QLatin1String("Ctrl+-");
    return result;
}

static QString normalizeShortcut(const QString &shortcut, const QString &fallback)
{
    const QString canonical = canonicalizeShortcut(shortcut);
    if (canonical.isEmpty())
        return fallback;
    const QKeySequence seq(canonical);
    if (!seq.isEmpty() && seq[0].key() != Qt::Key_unknown) {
        const QString portable = seq.toString(QKeySequence::PortableText);
        return portable.isEmpty() ? canonical : portable;
    }
    // Word-form translations (PgDn, ++, -, =) that Qt parses as unknown
    // but are valid portable forms; preserve them instead of falling back.
    if (canonical.contains(QLatin1String("PgUp")) || canonical.contains(QLatin1String("PgDn"))
        || canonical.contains(QLatin1String("++")) || canonical.contains(QLatin1String("-"))
        || canonical.contains(QLatin1String("=")))
        return canonical;
    return fallback;
}

void Settings::setToggleShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("F12"));
    if (m_toggleShortcut == next)
        return;
    m_toggleShortcut = next;
    store().setValue(QStringLiteral("toggleShortcut"), m_toggleShortcut);
    emit settingsChanged();
}

void Settings::setFocusLeftShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Alt+Left"));
    if (m_focusLeftShortcut == next)
        return;
    m_focusLeftShortcut = next;
    store().setValue(QStringLiteral("focusLeftShortcut"), m_focusLeftShortcut);
    emit settingsChanged();
}

void Settings::setFocusRightShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Alt+Right"));
    if (m_focusRightShortcut == next)
        return;
    m_focusRightShortcut = next;
    store().setValue(QStringLiteral("focusRightShortcut"), m_focusRightShortcut);
    emit settingsChanged();
}

void Settings::setFocusUpShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Alt+Up"));
    if (m_focusUpShortcut == next)
        return;
    m_focusUpShortcut = next;
    store().setValue(QStringLiteral("focusUpShortcut"), m_focusUpShortcut);
    emit settingsChanged();
}

void Settings::setFocusDownShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Alt+Down"));
    if (m_focusDownShortcut == next)
        return;
    m_focusDownShortcut = next;
    store().setValue(QStringLiteral("focusDownShortcut"), m_focusDownShortcut);
    emit settingsChanged();
}

void Settings::setTabLeftShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Shift+Left"));
    if (m_tabLeftShortcut == next)
        return;
    m_tabLeftShortcut = next;
    store().setValue(QStringLiteral("tabLeftShortcut"), m_tabLeftShortcut);
    emit settingsChanged();
}

void Settings::setTabRightShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Shift+Right"));
    if (m_tabRightShortcut == next)
        return;
    m_tabRightShortcut = next;
    store().setValue(QStringLiteral("tabRightShortcut"), m_tabRightShortcut);
    emit settingsChanged();
}

void Settings::setNewTabShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+T"));
    if (m_newTabShortcut == next)
        return;
    m_newTabShortcut = next;
    store().setValue(QStringLiteral("newTabShortcut"), m_newTabShortcut);
    emit settingsChanged();
}

void Settings::setCloseTabShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+W"));
    if (m_closeTabShortcut == next)
        return;
    m_closeTabShortcut = next;
    store().setValue(QStringLiteral("closeTabShortcut"), m_closeTabShortcut);
    emit settingsChanged();
}

void Settings::setTabPageUpShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+PgUp"));
    if (m_tabPageUpShortcut == next)
        return;
    m_tabPageUpShortcut = next;
    store().setValue(QStringLiteral("tabPageUpShortcut"), m_tabPageUpShortcut);
    emit settingsChanged();
}

void Settings::setTabPageDownShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+PgDn"));
    if (m_tabPageDownShortcut == next)
        return;
    m_tabPageDownShortcut = next;
    store().setValue(QStringLiteral("tabPageDownShortcut"), m_tabPageDownShortcut);
    emit settingsChanged();
}

void Settings::setCopyShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+C"));
    if (m_copyShortcut == next)
        return;
    m_copyShortcut = next;
    store().setValue(QStringLiteral("copyShortcut"), m_copyShortcut);
    emit settingsChanged();
}

void Settings::setPasteShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+V"));
    if (m_pasteShortcut == next)
        return;
    m_pasteShortcut = next;
    store().setValue(QStringLiteral("pasteShortcut"), m_pasteShortcut);
    emit settingsChanged();
}

void Settings::setPasteInsertShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Shift+Insert"));
    if (m_pasteInsertShortcut == next)
        return;
    m_pasteInsertShortcut = next;
    store().setValue(QStringLiteral("pasteInsertShortcut"), m_pasteInsertShortcut);
    emit settingsChanged();
}

void Settings::setCopyInsertShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Insert"));
    if (m_copyInsertShortcut == next)
        return;
    m_copyInsertShortcut = next;
    store().setValue(QStringLiteral("copyInsertShortcut"), m_copyInsertShortcut);
    emit settingsChanged();
}

void Settings::setNewTabShiftShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+T"));
    if (m_newTabShiftShortcut == next)
        return;
    m_newTabShiftShortcut = next;
    store().setValue(QStringLiteral("newTabShiftShortcut"), m_newTabShiftShortcut);
    emit settingsChanged();
}

void Settings::setClosePaneShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+W"));
    if (m_closePaneShortcut == next)
        return;
    m_closePaneShortcut = next;
    store().setValue(QStringLiteral("closePaneShortcut"), m_closePaneShortcut);
    emit settingsChanged();
}

void Settings::setSplitVerticalShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+E"));
    if (m_splitVerticalShortcut == next)
        return;
    m_splitVerticalShortcut = next;
    store().setValue(QStringLiteral("splitVerticalShortcut"), m_splitVerticalShortcut);
    emit settingsChanged();
}

void Settings::setSplitHorizontalShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+O"));
    if (m_splitHorizontalShortcut == next)
        return;
    m_splitHorizontalShortcut = next;
    store().setValue(QStringLiteral("splitHorizontalShortcut"), m_splitHorizontalShortcut);
    emit settingsChanged();
}

void Settings::setNextPaneShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+N"));
    if (m_nextPaneShortcut == next)
        return;
    m_nextPaneShortcut = next;
    store().setValue(QStringLiteral("nextPaneShortcut"), m_nextPaneShortcut);
    emit settingsChanged();
}

void Settings::setPreviousPaneShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+P"));
    if (m_previousPaneShortcut == next)
        return;
    m_previousPaneShortcut = next;
    store().setValue(QStringLiteral("previousPaneShortcut"), m_previousPaneShortcut);
    emit settingsChanged();
}

void Settings::setResizeLeftShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+Left"));
    if (m_resizeLeftShortcut == next)
        return;
    m_resizeLeftShortcut = next;
    store().setValue(QStringLiteral("resizeLeftShortcut"), m_resizeLeftShortcut);
    emit settingsChanged();
}

void Settings::setResizeRightShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+Right"));
    if (m_resizeRightShortcut == next)
        return;
    m_resizeRightShortcut = next;
    store().setValue(QStringLiteral("resizeRightShortcut"), m_resizeRightShortcut);
    emit settingsChanged();
}

void Settings::setResizeUpShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+Up"));
    if (m_resizeUpShortcut == next)
        return;
    m_resizeUpShortcut = next;
    store().setValue(QStringLiteral("resizeUpShortcut"), m_resizeUpShortcut);
    emit settingsChanged();
}

void Settings::setResizeDownShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+Down"));
    if (m_resizeDownShortcut == next)
        return;
    m_resizeDownShortcut = next;
    store().setValue(QStringLiteral("resizeDownShortcut"), m_resizeDownShortcut);
    emit settingsChanged();
}

void Settings::setFontIncreaseShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+++"));
    if (m_fontIncreaseShortcut == next)
        return;
    m_fontIncreaseShortcut = next;
    store().setValue(QStringLiteral("fontIncreaseShortcut"), m_fontIncreaseShortcut);
    emit settingsChanged();
}

void Settings::setFontDecreaseShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+-"));
    if (m_fontDecreaseShortcut == next)
        return;
    m_fontDecreaseShortcut = next;
    store().setValue(QStringLiteral("fontDecreaseShortcut"), m_fontDecreaseShortcut);
    emit settingsChanged();
}

void Settings::setFontResetShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+0"));
    if (m_fontResetShortcut == next)
        return;
    m_fontResetShortcut = next;
    store().setValue(QStringLiteral("fontResetShortcut"), m_fontResetShortcut);
    emit settingsChanged();
}

void Settings::setResetPaneShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+R"));
    if (m_resetPaneShortcut == next)
        return;
    m_resetPaneShortcut = next;
    store().setValue(QStringLiteral("resetPaneShortcut"), m_resetPaneShortcut);
    emit settingsChanged();
}

void Settings::setResetAllShortcut(const QString &shortcut)
{
    const QString next = normalizeShortcut(shortcut, QStringLiteral("Ctrl+Shift+G"));
    if (m_resetAllShortcut == next)
        return;
    m_resetAllShortcut = next;
    store().setValue(QStringLiteral("resetAllShortcut"), m_resetAllShortcut);
    emit settingsChanged();
}

void Settings::setPaneFocusWrap(bool wrap)
{
    if (m_paneFocusWrap == wrap)
        return;
    m_paneFocusWrap = wrap;
    store().setValue(QStringLiteral("paneFocusWrap"), m_paneFocusWrap);
    emit settingsChanged();
}

void Settings::setDividerDoubleClickEnabled(bool enabled)
{
    if (m_dividerDoubleClickEnabled == enabled)
        return;
    m_dividerDoubleClickEnabled = enabled;
    store().setValue(QStringLiteral("dividerDoubleClickEnabled"), m_dividerDoubleClickEnabled);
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

void Settings::setWindowBorderColor(const QColor &color)
{
    if (m_windowBorderColor == color)
        return;
    m_windowBorderColor = color;
    store().setValue(QStringLiteral("windowBorderColor"), color);
    emit settingsChanged();
}

void Settings::setWindowBorderWidth(int width)
{
    width = qBound(0, width, 8);
    if (m_windowBorderWidth == width)
        return;
    m_windowBorderWidth = width;
    store().setValue(QStringLiteral("windowBorderWidth"), m_windowBorderWidth);
    emit settingsChanged();
}

void Settings::setWindowBorderEnabled(bool enabled)
{
    if (m_windowBorderEnabled == enabled)
        return;
    m_windowBorderEnabled = enabled;
    store().setValue(QStringLiteral("windowBorderEnabled"), m_windowBorderEnabled);
    emit settingsChanged();
}

QFont Settings::font() const
{
    QFont font;
    font.setFamilies({m_fontFamily,
                      QStringLiteral("MesloLGS NF"),
                      QStringLiteral("PowerlineSymbols"),
                      QStringLiteral("Noto Sans Symbols"),
                      QStringLiteral("Noto Sans Symbols2"),
                      QStringLiteral("Noto Sans Mono"),
                      QStringLiteral("DejaVu Sans Mono"),
                      QStringLiteral("Ubuntu Mono")});
    font.setPixelSize(m_fontPixelSize);
    font.setStyleHint(QFont::Monospace);
    font.setFixedPitch(true);
    return font;
}

static int shortcutModifiers(int modifiers)
{
    return modifiers & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
}

QString Settings::shortcutFromKey(int key, int modifiers) const
{
    if (key == Qt::Key_Control || key == Qt::Key_Shift || key == Qt::Key_Alt || key == Qt::Key_Meta
        || key == Qt::Key_AltGr || key == Qt::Key_Super_L || key == Qt::Key_Super_R
        || key == Qt::Key_Hyper_L || key == Qt::Key_Hyper_R)
        return QString();
    const QKeySequence seq{QKeyCombination(Qt::KeyboardModifiers(shortcutModifiers(modifiers)), Qt::Key(key))};
    return seq.toString(QKeySequence::PortableText);
}

QString Settings::shortcutPreview(int modifiers) const
{
    const int mods = shortcutModifiers(modifiers);
    if (mods == 0)
        return QString();
    QStringList parts;
    if (mods & Qt::ControlModifier)
        parts.append(QStringLiteral("Ctrl"));
    if (mods & Qt::AltModifier)
        parts.append(QStringLiteral("Alt"));
    if (mods & Qt::ShiftModifier)
        parts.append(QStringLiteral("Shift"));
    if (mods & Qt::MetaModifier)
        parts.append(QStringLiteral("Meta"));
    return parts.join(QLatin1Char('+')) + QLatin1Char('+');
}

bool Settings::shortcutMatches(int key, int modifiers, const QString &shortcut) const
{
    const QString pressed = shortcutFromKey(key, modifiers);
    if (pressed.isEmpty() || shortcut.isEmpty())
        return false;
    const QString canonical = canonicalizeShortcut(shortcut);
    // Compare canonical strings directly: QKeySequence equality fails for
    // PgDn / ++ / - forms that parse as Key_unknown.
    if (canonicalizeShortcut(pressed) == canonical)
        return true;
    // "Ctrl+Plus" is delivered as Key_Equal+Shift+Ctrl on US layouts.
    // Accept Key_Equal/Key_Plus with Ctrl (with or without Shift) as Plus
    // when the binding is any Plus form.
    if ((key == Qt::Key_Equal || key == Qt::Key_Plus) && (modifiers & Qt::ControlModifier)) {
        const QStringList plusForms = {QStringLiteral("Ctrl++"), QStringLiteral("Ctrl+++"), QStringLiteral("Ctrl+Plus"),
                                       QStringLiteral("Ctrl+="), QStringLiteral("Ctrl+Shift++"), QStringLiteral("Ctrl+Shift+++"),
                                       QStringLiteral("Ctrl+Shift+="), QStringLiteral("Ctrl+Shift+Plus")};
        if (plusForms.contains(canonical))
            return true;
    }
    return false;
}

int Settings::resolvedWidth(int screenWidth) const
{
    const int screen = qMax(200, screenWidth);
    const int raw = m_drawerSizeMode == QLatin1String("percent")
        ? qRound(screen * m_drawerPercentWidth / 100.0)
        : m_drawerFixedWidth;
    return qBound(200, raw, screen);
}

int Settings::resolvedHeight(int screenHeight) const
{
    const int screen = qMax(200, screenHeight);
    const int raw = m_drawerSizeMode == QLatin1String("percent")
        ? qRound(screen * m_drawerPercentHeight / 100.0)
        : m_drawerFixedHeight;
    return qBound(200, raw, screen);
}

void Settings::setDrawerPixelSize(int width, int height, int screenWidth, int screenHeight)
{
    const int screenW = qMax(200, screenWidth);
    const int screenH = qMax(200, screenHeight);
    width = qBound(200, width, screenW);
    height = qBound(200, height, screenH);
    if (m_drawerSizeMode == QLatin1String("percent")) {
        setDrawerPercentWidth(qRound(100.0 * width / screenW));
        setDrawerPercentHeight(qRound(100.0 * height / screenH));
        return;
    }
    setDrawerFixedWidth(width);
    setDrawerFixedHeight(height);
}
