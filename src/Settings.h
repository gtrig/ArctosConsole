#pragma once

#include <QColor>
#include <QFont>
#include <QObject>
#include <QStringList>

// Persistent user settings (QSettings-backed): font, history size.
// Exposed to QML as the "settings" context property.
class Settings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString fontFamily READ fontFamily WRITE setFontFamily NOTIFY settingsChanged)
    Q_PROPERTY(QStringList fontFamilies READ fontFamilies CONSTANT)
    Q_PROPERTY(QFont font READ font NOTIFY settingsChanged)
    Q_PROPERTY(int fontPixelSize READ fontPixelSize WRITE setFontPixelSize NOTIFY settingsChanged)
    Q_PROPERTY(int historyLines READ historyLines WRITE setHistoryLines NOTIFY settingsChanged)
    Q_PROPERTY(QString shell READ shell WRITE setShell NOTIFY settingsChanged)
    Q_PROPERTY(QString backgroundMode READ backgroundMode WRITE setBackgroundMode NOTIFY settingsChanged)
    Q_PROPERTY(QString backgroundImage READ backgroundImage WRITE setBackgroundImage NOTIFY settingsChanged)
    Q_PROPERTY(int backgroundOpacity READ backgroundOpacity WRITE setBackgroundOpacity NOTIFY settingsChanged)
    Q_PROPERTY(QString backgroundEffect READ backgroundEffect WRITE setBackgroundEffect NOTIFY settingsChanged)
    Q_PROPERTY(int backgroundEffectStrength READ backgroundEffectStrength WRITE setBackgroundEffectStrength NOTIFY settingsChanged)
    Q_PROPERTY(QString drawerSizeMode READ drawerSizeMode WRITE setDrawerSizeMode NOTIFY settingsChanged)
    Q_PROPERTY(int drawerFixedHeight READ drawerFixedHeight WRITE setDrawerFixedHeight NOTIFY settingsChanged)
    Q_PROPERTY(int drawerPercentHeight READ drawerPercentHeight WRITE setDrawerPercentHeight NOTIFY settingsChanged)
    Q_PROPERTY(int drawerFixedWidth READ drawerFixedWidth WRITE setDrawerFixedWidth NOTIFY settingsChanged)
    Q_PROPERTY(int drawerPercentWidth READ drawerPercentWidth WRITE setDrawerPercentWidth NOTIFY settingsChanged)
    Q_PROPERTY(QString toggleShortcut READ toggleShortcut WRITE setToggleShortcut NOTIFY settingsChanged)
    Q_PROPERTY(QString focusLeftShortcut READ focusLeftShortcut WRITE setFocusLeftShortcut NOTIFY settingsChanged)
    Q_PROPERTY(QString focusRightShortcut READ focusRightShortcut WRITE setFocusRightShortcut NOTIFY settingsChanged)
    Q_PROPERTY(QString focusUpShortcut READ focusUpShortcut WRITE setFocusUpShortcut NOTIFY settingsChanged)
    Q_PROPERTY(QString focusDownShortcut READ focusDownShortcut WRITE setFocusDownShortcut NOTIFY settingsChanged)
    Q_PROPERTY(QString tabLeftShortcut READ tabLeftShortcut WRITE setTabLeftShortcut NOTIFY settingsChanged)
    Q_PROPERTY(QString tabRightShortcut READ tabRightShortcut WRITE setTabRightShortcut NOTIFY settingsChanged)
    Q_PROPERTY(QString newTabShortcut READ newTabShortcut WRITE setNewTabShortcut NOTIFY settingsChanged)
    Q_PROPERTY(QString closeTabShortcut READ closeTabShortcut WRITE setCloseTabShortcut NOTIFY settingsChanged)
    Q_PROPERTY(bool paneFocusWrap READ paneFocusWrap WRITE setPaneFocusWrap NOTIFY settingsChanged)
    Q_PROPERTY(bool dividerDoubleClickEnabled READ dividerDoubleClickEnabled WRITE setDividerDoubleClickEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool logging READ logging WRITE setLogging NOTIFY settingsChanged)
    Q_PROPERTY(QColor foreground READ foreground WRITE setForeground NOTIFY settingsChanged)
    Q_PROPERTY(QColor background READ background WRITE setBackground NOTIFY settingsChanged)
public:
    explicit Settings(QObject *parent = nullptr);

    QString fontFamily() const;
    QStringList fontFamilies() const { return m_fontFamilies; }
    int fontPixelSize() const;
    int historyLines() const;
    QString shell() const;
    QString backgroundMode() const;
    QString backgroundImage() const;
    int backgroundOpacity() const;
    QString backgroundEffect() const;
    int backgroundEffectStrength() const;
    QString drawerSizeMode() const;
    int drawerFixedHeight() const;
    int drawerPercentHeight() const;
    int drawerFixedWidth() const;
    int drawerPercentWidth() const;
    QString toggleShortcut() const;
    QString focusLeftShortcut() const;
    QString focusRightShortcut() const;
    QString focusUpShortcut() const;
    QString focusDownShortcut() const;
    QString tabLeftShortcut() const;
    QString tabRightShortcut() const;
    QString newTabShortcut() const;
    QString closeTabShortcut() const;
    bool paneFocusWrap() const;
    bool dividerDoubleClickEnabled() const;
    bool logging() const;
    QColor foreground() const;
    QColor background() const;

    void setFontFamily(const QString &family);
    void setFontPixelSize(int size);
    void setHistoryLines(int lines);
    void setShell(const QString &shell);
    void setBackgroundMode(const QString &mode);
    void setBackgroundImage(const QString &image);
    void setBackgroundOpacity(int opacity);
    void setBackgroundEffect(const QString &effect);
    void setBackgroundEffectStrength(int strength);
    void setDrawerSizeMode(const QString &mode);
    void setDrawerFixedHeight(int height);
    void setDrawerPercentHeight(int percent);
    void setDrawerFixedWidth(int width);
    void setDrawerPercentWidth(int percent);
    void setToggleShortcut(const QString &shortcut);
    void setFocusLeftShortcut(const QString &shortcut);
    void setFocusRightShortcut(const QString &shortcut);
    void setFocusUpShortcut(const QString &shortcut);
    void setFocusDownShortcut(const QString &shortcut);
    void setTabLeftShortcut(const QString &shortcut);
    void setTabRightShortcut(const QString &shortcut);
    void setNewTabShortcut(const QString &shortcut);
    void setCloseTabShortcut(const QString &shortcut);
    void setPaneFocusWrap(bool wrap);
    void setDividerDoubleClickEnabled(bool enabled);
    void setLogging(bool enabled);
    void setForeground(const QColor &color);
    void setBackground(const QColor &color);

    QFont font() const;
    static void loadBundledFonts();
    Q_INVOKABLE QString shortcutFromKey(int key, int modifiers) const;
    Q_INVOKABLE QString shortcutPreview(int modifiers) const;
    Q_INVOKABLE bool shortcutMatches(int key, int modifiers, const QString &shortcut) const;
    Q_INVOKABLE int resolvedWidth(int screenWidth) const;
    Q_INVOKABLE int resolvedHeight(int screenHeight) const;
    Q_INVOKABLE void setDrawerPixelSize(int width, int height, int screenWidth, int screenHeight);

signals:
    void settingsChanged();

private:
    QStringList collectFontFamilies() const;

    QString m_fontFamily = QStringLiteral("MesloLGS NF");
    QStringList m_fontFamilies;
    int m_fontPixelSize = 14;
    int m_historyLines = 1000;
    QString m_shell;
    QString m_backgroundMode = QStringLiteral("color");
    QString m_backgroundImage;
    int m_backgroundOpacity = 100;
    QString m_backgroundEffect = QStringLiteral("none");
    int m_backgroundEffectStrength = 60;
    QString m_drawerSizeMode = QStringLiteral("fixed");
    int m_drawerFixedHeight = 520;
    int m_drawerPercentHeight = 55;
    int m_drawerFixedWidth = 1200;
    int m_drawerPercentWidth = 60;
    QString m_toggleShortcut = QStringLiteral("F12");
    QString m_focusLeftShortcut = QStringLiteral("Alt+Left");
    QString m_focusRightShortcut = QStringLiteral("Alt+Right");
    QString m_focusUpShortcut = QStringLiteral("Alt+Up");
    QString m_focusDownShortcut = QStringLiteral("Alt+Down");
    QString m_tabLeftShortcut = QStringLiteral("Shift+Left");
    QString m_tabRightShortcut = QStringLiteral("Shift+Right");
    QString m_newTabShortcut = QStringLiteral("Ctrl+T");
    QString m_closeTabShortcut = QStringLiteral("Ctrl+W");
    bool m_paneFocusWrap = false;
    bool m_dividerDoubleClickEnabled = true;
    bool m_logging = false;
    QColor m_foreground{255, 255, 255};
    QColor m_background{26, 27, 38};
};
