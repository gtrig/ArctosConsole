#pragma once

#include <QVector>
#include <QVariantList>

class VTermBridge;

// Owns the tabbed sessions; QML binds to sessions() for the tab bar and
// StackLayout, and reads currentTitle for the window title.
class SessionManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList sessions READ sessions NOTIFY sessionsChanged)
    Q_PROPERTY(QString currentTitle READ currentTitle NOTIFY titleChanged)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentChanged)
public:
    explicit SessionManager(QObject *parent = nullptr);

    QVariantList sessions() const;
    QString currentTitle() const;
    int currentIndex() const { return m_current; }
    void setCurrentIndex(int index);

    Q_INVOKABLE void addSession();
    Q_INVOKABLE void closeSession(int index);
    Q_INVOKABLE VTermBridge *bridgeAt(int index) const;

signals:
    void sessionsChanged();
    void titleChanged();
    void currentChanged();

private:
    QVector<VTermBridge *> m_bridges;
    int m_current = 0;
};