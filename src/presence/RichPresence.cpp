#include "presence/RichPresence.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QJsonDocument>
#include <QtEndian>

QString RichPresence::defaultPipeBase() {
#ifdef Q_OS_WIN
    return "discord-ipc-";
#else
    return qEnvironmentVariable("XDG_RUNTIME_DIR", "/tmp") + "/discord-ipc-";
#endif
}
RichPresence::RichPresence(QString clientId, QString pipeBase, int intervalMs, QObject *parent)
    : QObject(parent), m_clientId(std::move(clientId)), m_pipeBase(std::move(pipeBase)) {
    connect(&m_socket, &QLocalSocket::connected, this, [this] { send(0, {{"v", 1}, {"client_id", m_clientId}}); });
    connect(&m_socket, &QLocalSocket::readyRead, this, &RichPresence::read);
    connect(&m_socket, &QLocalSocket::disconnected, this, [this] { m_ready = false; setStatus("Bağlı değil"); });
    connect(&m_timer, &QTimer::timeout, this, [this] {
        if (m_socket.state() == QLocalSocket::UnconnectedState) connectPipe();
        else flush();
    });
    m_timer.start(intervalMs);
}
void RichPresence::connectPipe() {
    if (!m_enabled || m_activity.isEmpty()) return;
    m_buffer.clear();
    m_sent = {};
    m_socket.connectToServer(m_pipeBase + QString::number(m_pipe));
    if (m_socket.state() == QLocalSocket::UnconnectedState) { // try the next pipe number on the next tick
        m_pipe = (m_pipe + 1) % 10;
        setStatus("Discord masaüstü uygulaması bulunamadı");
    }
}
void RichPresence::send(int opcode, const QJsonObject &o) {
    const QByteArray json = QJsonDocument(o).toJson(QJsonDocument::Compact);
    QByteArray head(8, 0);
    qToLittleEndian<qint32>(opcode, head.data());
    qToLittleEndian<qint32>(qint32(json.size()), head.data() + 4);
    m_socket.write(head + json);
    m_socket.flush();
}
void RichPresence::read() {
    m_buffer += m_socket.readAll();
    while (m_buffer.size() >= 8) {
        const qint32 op = qFromLittleEndian<qint32>(m_buffer.constData());
        const qint32 len = qFromLittleEndian<qint32>(m_buffer.constData() + 4);
        if (len < 0 || len > 65536) return m_socket.abort();
        if (m_buffer.size() < 8 + len) return;
        const QJsonObject o = QJsonDocument::fromJson(m_buffer.mid(8, len)).object();
        m_buffer.remove(0, 8 + len);
        if (op == 3) send(4, o);                    // ping -> pong
        else if (op == 2) { setStatus("Discord bağlantıyı reddetti"); return m_socket.abort(); }
        else if (o["evt"].toString() == "READY") { m_ready = true; m_dirty = true; setStatus("Bağlı"); flush(); }
        else if (o["evt"].toString() == "ERROR") setStatus("Discord hatası: " + o["data"].toObject()["message"].toString());
    }
}
void RichPresence::flush() {
    if (!m_ready || !(m_dirty || m_activity != m_sent)) return;
    QJsonObject args{{"pid", QCoreApplication::applicationPid()}};
    if (m_enabled && !m_activity.isEmpty()) args["activity"] = m_activity; // omitted = clear
    send(1, {{"cmd", "SET_ACTIVITY"}, {"args", args}, {"nonce", QString::number(++m_nonce)}});
    m_sent = m_activity;
    m_dirty = false;
}
void RichPresence::update(bool playing, const QString &title, const QString &artist, qint64 positionMs,
                          qint64 durationMs, const QString &coverUrl) {
    QJsonObject a;
    if (playing && !title.isEmpty()) {
        auto fit = [](QString s) { s = s.left(128); return s.size() < 2 ? s + "  " : s; };
        a["type"] = 2; // Listening
        a["details"] = fit(title);
        a["state"] = fit(artist.isEmpty() ? QString("Bilinmeyen sanatçı") : artist);
        a["assets"] = QJsonObject{{"large_image", coverUrl.startsWith("https://") ? coverUrl : QString("sonara")},
                                  {"large_text", "Sonara"}};
        if (durationMs > 0) {
            qint64 start = QDateTime::currentMSecsSinceEpoch() - positionMs;
            const QJsonObject old = m_activity["timestamps"].toObject();
            if (m_activity["details"] == a["details"] && qAbs(old["start"].toDouble() - start) < 3000)
                start = qint64(old["start"].toDouble()); // ignore timer jitter
            a["timestamps"] = QJsonObject{{"start", start}, {"end", start + durationMs}};
        }
    }
    m_activity = a;
}
void RichPresence::setEnabled(bool on) {
    if (on == m_enabled) return;
    m_enabled = on; m_dirty = true;
    flush();
    emit enabledChanged(on);
    emit changed();
}
void RichPresence::setStatus(const QString &s) { if (s != m_status) { m_status = s; emit changed(); } }
