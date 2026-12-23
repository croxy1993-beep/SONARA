#include "auth/DiscordAuth.h"
#include <QCryptographicHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QRandomGenerator>
#include <QTcpSocket>

static QByteArray randomToken() {
    quint32 words[8];
    QRandomGenerator::system()->fillRange(words);
    return QByteArray(reinterpret_cast<char *>(words), sizeof words)
        .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
}
QByteArray DiscordAuth::challengeFor(const QByteArray &v) {
    return QCryptographicHash::hash(v, QCryptographicHash::Sha256)
        .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
}
static QNetworkRequest formRequest(const QString &url) {
    QNetworkRequest r{QUrl(url)};
    r.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    r.setTransferTimeout(15000);
    return r;
}

DiscordAuth::DiscordAuth(Config c, QObject *parent) : QObject(parent), m_c(std::move(c)), m_store(m_c.tokenPath) {
    m_check.setInterval(5 * 60 * 1000);
    connect(&m_check, &QTimer::timeout, this, &DiscordAuth::validate);
    m_loginTimeout.setSingleShot(true);
    m_loginTimeout.setInterval(3 * 60 * 1000);
    connect(&m_loginTimeout, &QTimer::timeout, this, [this] { fail("Giriş zaman aşımına uğradı."); });
    connect(&m_server, &QTcpServer::newConnection, this, [this] {
        while (QTcpSocket *s = m_server.nextPendingConnection()) {
            connect(s, &QTcpSocket::readyRead, this, [this, s] { handleCallback(s); });
            connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
        }
    });
}

void DiscordAuth::login() {
    if (m_c.clientId.isEmpty()) return fail("Discord Application ID ayarlanmamış.");
    m_server.close();
    if (!m_server.listen(QHostAddress::LocalHost, m_c.port)) return fail("Giriş portu kullanımda.");
    m_verifier = randomToken();
    m_state = randomToken();
    QUrlQuery q;
    q.addQueryItem("client_id", m_c.clientId);
    q.addQueryItem("response_type", "code");
    q.addQueryItem("redirect_uri", QString("http://127.0.0.1:%1/callback").arg(m_c.port));
    q.addQueryItem("scope", "identify");
    q.addQueryItem("state", m_state);
    q.addQueryItem("code_challenge", challengeFor(m_verifier));
    q.addQueryItem("code_challenge_method", "S256");
    QUrl url("https://discord.com/oauth2/authorize");
    url.setQuery(q);
    m_busy = true; m_error.clear(); emit changed();
    m_loginTimeout.start();
    if (m_c.openBrowser) m_c.openBrowser(url);
}

void DiscordAuth::handleCallback(QTcpSocket *s) {
    if (!s->peek(16384).contains("\r\n\r\n")) return; // wait for all headers
    const QList<QByteArray> parts = s->readAll().split(' ');
    const QUrl url = QUrl::fromEncoded(parts.value(1));
    const QUrlQuery q(url);
    const bool valid = url.path() == "/callback" && !m_state.isEmpty() && q.queryItemValue("state").toUtf8() == m_state;
    const QByteArray page = QString("<!doctype html><meta charset=utf-8><title>Sonara</title>"
        "<body style='background:#10041f;color:#fff;font:22px sans-serif;text-align:center;padding-top:20vh'>"
        "<h1 style='color:#b366ff'>Sonara</h1><p>%1</p>")
        .arg(valid ? "Discord yanıtı alındı. Bu sekmeyi kapatıp Sonara'ya dönebilirsiniz." : "Geçersiz istek.").toUtf8();
    s->write(QByteArray(valid ? "HTTP/1.1 200 OK" : "HTTP/1.1 400 Bad Request")
             + "\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\nContent-Length: "
             + QByteArray::number(page.size()) + "\r\n\r\n" + page);
    s->disconnectFromHost();
    if (!valid) return; // unrelated or forged request: keep waiting
    m_state.clear();
    m_server.close();
    m_loginTimeout.stop();
    const QString code = q.queryItemValue("code");
    if (code.isEmpty()) return fail("Discord yetkilendirmesi reddedildi.");
    QUrlQuery form;
    form.addQueryItem("grant_type", "authorization_code");
    form.addQueryItem("code", code);
    form.addQueryItem("redirect_uri", QString("http://127.0.0.1:%1/callback").arg(m_c.port));
    form.addQueryItem("code_verifier", m_verifier);
    requestToken(form);
}

void DiscordAuth::restore() {
    const QString refresh = m_store.load();
    if (refresh.isEmpty()) return;
    m_busy = true; emit changed();
    QUrlQuery form;
    form.addQueryItem("grant_type", "refresh_token");
    form.addQueryItem("refresh_token", refresh);
    requestToken(form);
}

void DiscordAuth::requestToken(QUrlQuery form) {
    form.addQueryItem("client_id", m_c.clientId); // public client: no secret
    auto *reply = m_net.post(formRequest(m_c.apiBase + "/oauth2/token"), form.toString(QUrl::FullyEncoded).toUtf8());
    const int gen = m_generation;
    connect(reply, &QNetworkReply::finished, this, [this, reply, gen] {
        reply->deleteLater();
        if (gen != m_generation) return;
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        if (o.value("error").toString() == "invalid_grant") return endSession("Discord oturumu geçersiz. Yeniden giriş yapın.");
        m_access = o.value("access_token").toString();
        if (reply->error() != QNetworkReply::NoError || m_access.isEmpty()) {
            const QString code = o.value("error").toString();
            return fail("Discord'a bağlanılamadı." + (code.isEmpty() ? QString() : " (" + code + ")"));
        }
        m_store.save(o.value("refresh_token").toString());
        fetchUser();
    });
}

void DiscordAuth::fetchUser() {
    QNetworkRequest r{QUrl(m_c.apiBase + "/users/@me")};
    r.setRawHeader("Authorization", "Bearer " + m_access.toUtf8());
    r.setTransferTimeout(15000);
    auto *reply = m_net.get(r);
    const int gen = m_generation;
    connect(reply, &QNetworkReply::finished, this, [this, reply, gen] {
        reply->deleteLater();
        if (gen != m_generation) return;
        if (reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 401) {
            m_access.clear();
            return restore(); // expired or revoked: a refresh tells which
        }
        if (reply->error() != QNetworkReply::NoError) return fail("Discord profili alınamadı.");
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        const QString id = o.value("id").toString(), hash = o.value("avatar").toString();
        if (id.isEmpty()) return fail("Discord profili alınamadı.");
        m_id = id;
        m_username = o.value("global_name").toString();
        if (m_username.isEmpty()) m_username = o.value("username").toString();
        m_avatar = hash.isEmpty()
            ? QString("https://cdn.discordapp.com/embed/avatars/%1.png").arg((id.toULongLong() >> 22) % 6)
            : QString("https://cdn.discordapp.com/avatars/%1/%2.png").arg(id, hash);
        m_loggedIn = true; m_busy = false; m_error.clear();
        m_check.start();
        emit changed();
    });
}

void DiscordAuth::validate() { if (m_loggedIn) fetchUser(); }

void DiscordAuth::logout() {
    const QString token = m_store.load();
    if (!token.isEmpty()) {
        QUrlQuery form;
        form.addQueryItem("token", token);
        form.addQueryItem("client_id", m_c.clientId);
        auto *reply = m_net.post(formRequest(m_c.apiBase + "/oauth2/token/revoke"), form.toString(QUrl::FullyEncoded).toUtf8());
        connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    }
    endSession({});
}

void DiscordAuth::endSession(const QString &error) {
    ++m_generation;
    m_store.clear(); m_check.stop(); m_access.clear(); m_id.clear(); m_username.clear(); m_avatar.clear();
    m_loggedIn = false;
    fail(error);
}
void DiscordAuth::fail(const QString &error) {
    m_server.close(); m_loginTimeout.stop(); m_state.clear();
    m_busy = false; m_error = error; emit changed();
}
