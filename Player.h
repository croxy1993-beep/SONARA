#pragma once
#include <QAudioOutput>
#include <QJsonObject>
#include <QMediaPlayer>
#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QVariantList>

// Local-file player and library. The library, favorites, playlists and theme are saved as JSON.
class Player : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY changed)
    Q_PROPERTY(QStringList playlists READ playlists NOTIFY changed)
    Q_PROPERTY(QString view READ view WRITE setView NOTIFY changed)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY changed)
    Q_PROPERTY(QString current READ current NOTIFY changed)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString artist READ artist NOTIFY changed)
    Q_PROPERTY(QString lyrics READ lyrics NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool favorite READ favorite NOTIFY changed)
    Q_PROPERTY(bool playing READ playing NOTIFY changed)
    Q_PROPERTY(bool shuffle READ shuffle WRITE setShuffle NOTIFY changed)
    Q_PROPERTY(int repeat READ repeat WRITE setRepeat NOTIFY changed)
    Q_PROPERTY(QString accent READ accent WRITE setAccent NOTIFY changed)
    Q_PROPERTY(double volume READ volume WRITE setVolume NOTIFY changed)
    Q_PROPERTY(qint64 position READ position NOTIFY timeChanged)
    Q_PROPERTY(qint64 duration READ duration NOTIFY timeChanged)
public:
    explicit Player(const QString &dataFile, QObject *parent = nullptr);
    QVariantList tracks() const;
    QStringList playlists() const { return m_lists.keys(); }
    QString view() const { return m_view; }
    QString query() const { return m_query; }
    QString current() const { return m_current; }
    QString title() const;
    QString lyrics() const;
    QString songTitle() const; // tag, else file name "Artist - Title"
    QString artist() const;
    QString error() const { return m_error; }
    QString accent() const { return m_accent; }
    bool favorite() const { return m_favorites.contains(m_current); }
    bool playing() const { return m_player.playbackState() == QMediaPlayer::PlayingState; }
    bool shuffle() const { return m_shuffle; }
    int repeat() const { return m_repeat; } // 0 off, 1 all, 2 one
    double volume() const { return m_output.volume(); }
    qint64 position() const { return m_player.position(); }
    qint64 duration() const { return m_player.duration(); }
    void setView(const QString &v) { m_view = v; emit changed(); }
    void setQuery(const QString &q) { m_query = q; emit changed(); }
    void setShuffle(bool s) { m_shuffle = s; emit changed(); }
    void setRepeat(int r) { m_repeat = r % 3; emit changed(); }
    void setAccent(const QString &a) { m_accent = a; save(); emit changed(); }
    void setVolume(double v) { m_output.setVolume(float(v)); emit changed(); }

    Q_INVOKABLE void addFolder(const QUrl &folder);
    Q_INVOKABLE void addFiles(const QList<QUrl> &files);
    Q_INVOKABLE void play(const QString &path);
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void next(bool automatic = false);
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seek(qint64 ms) { m_player.setPosition(ms); }
    Q_INVOKABLE void stop() { m_player.stop(); }
    Q_INVOKABLE void toggleFavorite();
    Q_INVOKABLE void addToPlaylist(const QString &name, const QString &path = {});
    Q_INVOKABLE void toggleFavoritePath(const QString &path);
    Q_INVOKABLE void remove(const QString &path); // library only; the file stays on disk
signals:
    void changed();
    void timeChanged();
private:
    QStringList visible() const;
    void save() const;
    void probeNext();
    QMediaPlayer m_probe; // reads tags of one file at a time
    QStringList m_pending;
    QString m_probing;
    QJsonObject m_meta;
    QString m_file, m_view = "all", m_query, m_current, m_error, m_accent = "#8b22e8";
    QStringList m_library, m_favorites, m_recent, m_queue;
    QMap<QString, QStringList> m_lists;
    QAudioOutput m_output;
    QMediaPlayer m_player;
    bool m_shuffle = false;
    int m_repeat = 0;
};
