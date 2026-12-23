#include "player/Player.h"
#include <QDataStream>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

static void wav(const QString &path) { // one second of silence
    QFile f(path); f.open(QIODevice::WriteOnly);
    QDataStream s(&f); s.setByteOrder(QDataStream::LittleEndian);
    const quint32 n = 16000;
    s.writeRawData("RIFF", 4); s << quint32(36 + n); s.writeRawData("WAVEfmt ", 8);
    s << quint32(16) << quint16(1) << quint16(1) << quint32(8000) << quint32(16000) << quint16(2) << quint16(16);
    s.writeRawData("data", 4); s << n; f.write(QByteArray(n, 0));
}
class TstPlayer : public QObject {
    Q_OBJECT
private slots:
    void libraryQueueAndPersistence() {
        QTemporaryDir d;
        wav(d.filePath("a.wav")); wav(d.filePath("b.wav"));
        QFile l(d.filePath("a.txt")); l.open(QIODevice::WriteOnly); l.write("soz"); l.close();
        const QString data = d.filePath("lib.json");
        {
            Player p(data);
            p.addFolder(QUrl::fromLocalFile(d.path()));
            QCOMPARE(p.tracks().size(), 2);
            const QString a = d.filePath("a.wav");
            p.play(a);
            QTRY_VERIFY(p.duration() > 900);
            QCOMPARE(p.lyrics(), "soz");
            p.next(); QCOMPARE(p.title(), "b");
            p.next(true); QCOMPARE(p.title(), "b"); // repeat off: stays at end
            p.setRepeat(1); p.next(true); QCOMPARE(p.title(), "a");
            p.setShuffle(true); p.next(); QCOMPARE(p.title(), "b");
            p.toggleFavorite(); p.addToPlaylist("liste");
        }
        Player p(data);
        QCOMPARE(p.tracks().size(), 2);
        p.addFiles({QUrl::fromLocalFile(d.path())}); // dropping the folder again adds nothing
        QCOMPARE(p.tracks().size(), 2);
        p.play(d.filePath("a.wav"));
        QTRY_VERIFY(p.tracks().first().toMap()["info"].toString().contains("0:01"));
        for (const char *v : {"fav", "list:liste"}) { p.setView(v); QCOMPARE(p.tracks().size(), 1); }
        p.setView("recent"); QCOMPARE(p.tracks().size(), 2);
        p.setView("all"); p.setQuery("A"); QCOMPARE(p.tracks().size(), 1);
        p.setQuery("");
        QFile::remove(d.filePath("b.wav"));
        QVERIFY(p.tracks().last().toMap()["info"].toString().startsWith("Dosya bulunamad"));
        p.remove(d.filePath("b.wav")); QCOMPARE(p.tracks().size(), 1);
        const QString mp3 = qEnvironmentVariable("SONARA_TEST_MP3");
        if (!mp3.isEmpty()) {
            p.addFiles({QUrl::fromLocalFile(mp3)});
            QTRY_COMPARE(p.tracks().last().toMap()["title"].toString(), "Deneme");
            QVERIFY(p.tracks().last().toMap()["info"].toString().startsWith("Sanatci"));
            QVERIFY(!p.tracks().last().toMap()["cover"].toString().isEmpty());
        }
    }
};
QTEST_GUILESS_MAIN(TstPlayer)
#include "tst_player.moc"
