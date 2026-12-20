#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>

class QSocketNotifier;

// Owns the child shell process and the master pty fd.
class Pty : public QObject {
    Q_OBJECT
public:
    explicit Pty(QObject *parent = nullptr);
    ~Pty() override;

    bool start();
    void stop();
    void write(const char *data, int len);
    void resize(int rows, int cols);
    QString errorString() const { return m_error; }
    bool isRunning() const { return m_fd >= 0; }

signals:
    void dataReady(const QByteArray &data);
    void exited();

private:
    void readReady();

    int m_fd = -1;
    int m_pid = -1;
    QSocketNotifier *m_notifier = nullptr;
    QString m_error;
};