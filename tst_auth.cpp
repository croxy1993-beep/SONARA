#include "auth/DiscordAuth.h"
#include <QSignalSpy>
#include <QTcpSocket>
#include <QTest>

// Local stand-in for Discord's API; no real network traffic.
struct FakeDiscord : QTcpServer {
    bool revoked = false;
    FakeDiscord() {
        listen(QHostAddress::LocalHost);
        connect(this, &QTcpServer::newConnection, this, [this] {
            auto *s = nextPendingConnection();
            connect(s, &QTcpSocket::readyRead, this, [this, s] {
                const QByteArray req = s->readAll();
                QByteArray status = "200 OK", body = "{\"id\":\"1\",\"username\":\"test\"}";
                if (req.startsWith("POST /oauth2/token "))
                    body = "{\"access_token\":\"a\",\"refresh_token\":\"r\"}";
                if (revoked) { status = req.startsWith("GET") ? "401 Unauthorized" : "400 Bad Request";
                               body = "{\"error\":\"invalid_grant\"}"; }
                s->write("HTTP/1.1 " + status + "\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: "
                         + QByteArray::number(body.size()) + "\r\n\r\n" + body);
                s->disconnectFromHost();
            });
        });
    }
};

class TstAuth : public QObject {
    Q_OBJECT
private slots:
    void pkceMatchesOpenssl() {
        QCOMPARE(DiscordAuth::challengeFor("sonara-pkce-test-verifier-0123456789abcdefghij"),
                 QByteArray("rBj_US2zenM0JcVKbf_5H3DKGr3OtMMQK_igdMwFaXw"));
    }
    void loginThenRevocation() {
        FakeDiscord server;
        QUrl opened;
        DiscordAuth::Config c;
        c.clientId = "123";
        c.tokenPath = "unused-session.bin";
        c.apiBase = QString("http://127.0.0.1:%1").arg(server.serverPort());
        c.openBrowser = [&](const QUrl &u) { opened = u; };
        DiscordAuth auth(c);
        auth.login();
        QVERIFY(!auth.loggedIn());
        QTcpSocket browser;
        auto callback = [&](const QString &state) {
            browser.abort();
            browser.connectToHost(QHostAddress::LocalHost, 53682);
            QVERIFY(browser.waitForConnected());
            browser.write(("GET /callback?code=x&state=" + state + " HTTP/1.1\r\n\r\n").toUtf8());
        };
        callback("forged");
        QTest::qWait(200);
        QVERIFY(!auth.loggedIn());
        callback(QUrlQuery(opened).queryItemValue("state"));
        QTRY_VERIFY(auth.loggedIn());
        QVERIFY(browser.readAll().contains("Content-Type: text/html"));
        QCOMPARE(auth.username(), "test");
        QCOMPARE(auth.userId(), "1");
        server.revoked = true;
        auth.validate();
        QTRY_VERIFY(!auth.loggedIn());
    }
};
QTEST_GUILESS_MAIN(TstAuth)
#include "tst_auth.moc"
