#pragma once
#include "auth/TokenStore.h"
#include <QNetworkAccessManager>
#include <QTcpServer>
#include <QTimer>
#include <QUrlQuery>
#include <functional>

class DiscordAuth : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString username READ username NOTIFY changed)
    Q_PROPERTY(QString userId READ userId NOTIFY changed)
    Q_PROPERTY(QString avatarUrl READ avatarUrl NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
public:
    struct Config {
        QString clientId;
        QString tokenPath;
        QString apiBase = "https://discord.com/api";
        quint16 port = 53682;
        std::function<void(const QUrl &)> openBrowser;
    };
    explicit DiscordAuth(Config c, QObject *parent = nullptr);
    bool loggedIn() const { return m_loggedIn; }
    bool busy() const { return m_busy; }
    QString username() const { return m_username; }
    QString userId() const { return m_id; }
    QString avatarUrl() const { return m_avatar; }
    QString error() const { return m_error; }
    static QByteArray challengeFor(const QByteArray &verifier);

    Q_INVOKABLE void login();
    Q_INVOKABLE void logout();
    Q_INVOKABLE void restore();   // silent sign-in with the stored refresh token
    Q_INVOKABLE void validate();  // detects revoked authorization
signals:
    void changed();
private:
    void handleCallback(QTcpSocket *socket);
    void requestToken(QUrlQuery form);
    void fetchUser();
    void endSession(const QString &error);
    void fail(const QString &error);
    Config m_c;
    TokenStore m_store;
    QNetworkAccessManager m_net;
    QTcpServer m_server;
    QTimer m_check, m_loginTimeout;
    QByteArray m_verifier, m_state;
    QString m_access, m_id, m_username, m_avatar, m_error;
    bool m_loggedIn = false, m_busy = false;
    int m_generation = 0; // replies from an ended session are ignored
};
