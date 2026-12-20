#pragma once

#include <QColor>
#include <QFont>
#include <QObject>

// Persistent user settings (QSettings-backed): font, history size.
// Exposed to QML as the "settings" context property.
class Settings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString fontFamily READ fontFamily WRITE setFontFamily NOTIFY settingsChanged)
    Q_PROPERTY(int fontPixelSize READ fontPixelSize WRITE setFontPixelSize NOTIFY settingsChanged)
    Q_PROPERTY(int historyLines READ historyLines WRITE setHistoryLines NOTIFY settingsChanged)
    Q_PROPERTY(QString shell READ shell WRITE setShell NOTIFY settingsChanged)
    Q_PROPERTY(QString backgroundMode READ backgroundMode WRITE setBackgroundMode NOTIFY settingsChanged)
    Q_PROPERTY(QString backgroundImage READ backgroundImage WRITE setBackgroundImage NOTIFY settingsChanged)
    Q_PROPERTY(int backgroundOpacity READ backgroundOpacity WRITE setBackgroundOpacity NOTIFY settingsChanged)
    Q_PROPERTY(QString drawerSizeMode READ drawerSizeMode WRITE setDrawerSizeMode NOTIFY settingsChanged)
    Q_PROPERTY(int drawerFixedHeight READ drawerFixedHeight WRITE setDrawerFixedHeight NOTIFY settingsChanged)
    Q_PROPERTY(int drawerPercentHeight READ drawerPercentHeight WRITE setDrawerPercentHeight NOTIFY settingsChanged)
    Q_PROPERTY(int drawerFixedWidth READ drawerFixedWidth WRITE setDrawerFixedWidth NOTIFY settingsChanged)
    Q_PROPERTY(int drawerPercentWidth READ drawerPercentWidth WRITE setDrawerPercentWidth NOTIFY settingsChanged)
    Q_PROPERTY(QColor foreground READ foreground WRITE setForeground NOTIFY settingsChanged)
    Q_PROPERTY(QColor background READ background WRITE setBackground NOTIFY settingsChanged)
public:
    explicit Settings(QObject *parent = nullptr);

    QString fontFamily() const;
    int fontPixelSize() const;
    int historyLines() const;
    QString shell() const;
    QString backgroundMode() const;
    QString backgroundImage() const;
    int backgroundOpacity() const;
    QString drawerSizeMode() const;
    int drawerFixedHeight() const;
    int drawerPercentHeight() const;
    int drawerFixedWidth() const;
    int drawerPercentWidth() const;
    QColor foreground() const;
    QColor background() const;

    void setFontFamily(const QString &family);
    void setFontPixelSize(int size);
    void setHistoryLines(int lines);
    void setShell(const QString &shell);
    void setBackgroundMode(const QString &mode);
    void setBackgroundImage(const QString &image);
    void setBackgroundOpacity(int opacity);
    void setDrawerSizeMode(const QString &mode);
    void setDrawerFixedHeight(int height);
    void setDrawerPercentHeight(int percent);
    void setDrawerFixedWidth(int width);
    void setDrawerPercentWidth(int percent);
    void setForeground(const QColor &color);
    void setBackground(const QColor &color);

    QFont font() const;

signals:
    void settingsChanged();

private:
    QString m_fontFamily = QStringLiteral("Monospace");
    int m_fontPixelSize = 14;
    int m_historyLines = 1000;
    QString m_shell;
    QString m_backgroundMode = QStringLiteral("color");
    QString m_backgroundImage;
    int m_backgroundOpacity = 100;
    QString m_drawerSizeMode = QStringLiteral("fixed");
    int m_drawerFixedHeight = 520;
    int m_drawerPercentHeight = 55;
    int m_drawerFixedWidth = 1200;
    int m_drawerPercentWidth = 60;
    QColor m_foreground{255, 255, 255};
    QColor m_background{26, 27, 38};
};