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
    Q_PROPERTY(QColor foreground READ foreground WRITE setForeground NOTIFY settingsChanged)
    Q_PROPERTY(QColor background READ background WRITE setBackground NOTIFY settingsChanged)
public:
    explicit Settings(QObject *parent = nullptr);

    QString fontFamily() const;
    int fontPixelSize() const;
    int historyLines() const;
    QColor foreground() const;
    QColor background() const;

    void setFontFamily(const QString &family);
    void setFontPixelSize(int size);
    void setHistoryLines(int lines);
    void setForeground(const QColor &color);
    void setBackground(const QColor &color);

    QFont font() const;

signals:
    void settingsChanged();

private:
    QString m_fontFamily = QStringLiteral("Monospace");
    int m_fontPixelSize = 14;
    int m_historyLines = 1000;
    QColor m_foreground{255, 255, 255};
    QColor m_background{26, 27, 38};
};