#include "presence/RichPresence.h"
#include <QJsonDocument>
#include <QLocalServer>
#include <QTemporaryDir>
#include <QTest>
#include <QtEndian>

static QJsonObject frame(QLocalSocket *s, int &op) {
    if (!QTest::qWaitFor([s] { return s->bytesAvailable() >= 8; })) return {};
    const QByteArray h = s->read(8);
    op = qFromLittleEndian<qint32>(h.constData());
    const int n = qFromLittleEndian<qint32>(h.constData() + 4);
    if (!QTest::qWaitFor([s, n] { return s->bytesAvailable() >= n; })) return {};
    return QJsonDocument::fromJson(s->read(n)).object();
}
class TstPresence : public QObject {
    Q_OBJECT
private slots:
    void handshakeActivityAndClear() { // local stand-in for the Discord client
        QTemporaryDir d;
        QLocalServer server;
        QVERIFY(server.listen(d.filePath("ipc-0")));
        RichPresence rpc("123", d.filePath("ipc-"), 50);
        rpc.update(true, "Şarkı", "Sanatçı", 1000, 60000);
        QTRY_VERIFY(server.hasPendingConnections());
        QLocalSocket *s = server.nextPendingConnection();
        int op = -1;
        QCOMPARE(frame(s, op)["client_id"].toString(), "123");
        QCOMPARE(op, 0);
        const QByteArray ready = R"({"cmd":"DISPATCH","evt":"READY"})";
        QByteArray h(8, 0);
        qToLittleEndian<qint32>(1, h.data());
        qToLittleEndian<qint32>(qint32(ready.size()), h.data() + 4);
        s->write(h + ready);
        QJsonObject a = frame(s, op)["args"].toObject()["activity"].toObject();
        QCOMPARE(a["type"].toInt(), 2);
        QCOMPARE(a["details"].toString(), "Şarkı");
        QCOMPARE(a["state"].toString(), "Sanatçı");
        rpc.setEnabled(false);
        const QJsonObject args = frame(s, op)["args"].toObject();
        QVERIFY(args.contains("pid") && !args.contains("activity"));
    }
};
QTEST_GUILESS_MAIN(TstPresence)
#include "tst_presence.moc"
