#pragma once
#include <QJsonObject>
#include <QLocalSocket>
#include <QTimer>

// Discord Rich Presence over the desktop client's local IPC pipe. Independent of OAuth and of any bot.
class RichPresence : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
public:
    RichPresence(QString clientId, QString pipeBase = defaultPipeBase(), int intervalMs = 4000, QObject *parent = nullptr);
    static QString defaultPipeBase();
    bool enabled() const { return m_enabled; }
    QString status() const { return m_status; }
    void setEnabled(bool on);
    // coverUrl must be a public https URL; otherwise the uploaded "sonara" art asset is shown.
    void update(bool playing, const QString &title, const QString &artist, qint64 positionMs, qint64 durationMs,
                const QString &coverUrl = {});
signals:
    void changed();
    void enabledChanged(bool on);
private:
    void connectPipe();
    void read();
    void flush();
    void send(int opcode, const QJsonObject &o);
    void setStatus(const QString &s);
    QString m_clientId, m_pipeBase, m_status = "Bağlı değil";
    QLocalSocket m_socket;
    QTimer m_timer; // also rate-limits updates
    QByteArray m_buffer;
    QJsonObject m_activity, m_sent;
    int m_pipe = 0, m_nonce = 0;
    bool m_ready = false, m_enabled = true, m_dirty = false;
};
