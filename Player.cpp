#include "player/Player.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMediaMetaData>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QTimer>
#include <algorithm>
#include <QCryptographicHash>
#include <QImage>

static const QStringList kAudio{"mp3", "flac", "wav", "ogg", "m4a", "aac", "opus", "wma"};
static QStringList strings(const QJsonValue &v) {
    QStringList out;
    for (const auto &x : v.toArray()) out << x.toString();
    return out;
}

Player::Player(const QString &dataFile, QObject *parent) : QObject(parent), m_file(dataFile) {
    QFile f(m_file);
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        m_library = strings(o["library"]); m_favorites = strings(o["favorites"]); m_recent = strings(o["recent"]);
        const QJsonObject lists = o["playlists"].toObject();
        for (const QString &k : lists.keys()) m_lists[k] = strings(lists[k]);
        m_accent = o["accent"].toString(m_accent);
        m_meta = o["meta"].toObject();
    }
    connect(&m_probe, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus s) {
        if (m_probing.isEmpty() || (s != QMediaPlayer::LoadedMedia && s != QMediaPlayer::InvalidMedia)) return;
        const QString path = m_probing;
        QTimer::singleShot(200, this, [this, path] { // duration can arrive just after "loaded"
        if (path != m_probing) return;
        const QMediaMetaData d = m_probe.metaData();
        QImage art = d.value(QMediaMetaData::ThumbnailImage).value<QImage>();
        if (art.isNull()) art = d.value(QMediaMetaData::CoverArtImage).value<QImage>();
        QString cover;
        if (!art.isNull()) {
            const QString dir = QFileInfo(m_file).path() + "/covers";
            QDir().mkpath(dir);
            cover = dir + "/" + QCryptographicHash::hash(m_probing.toUtf8(), QCryptographicHash::Sha1).toHex() + ".png";
            if (!art.scaled(256, 256, Qt::KeepAspectRatio).save(cover)) cover.clear();
        }
        m_meta[m_probing] = QJsonObject{{"title", d.stringValue(QMediaMetaData::Title)},
            {"artist", d.stringValue(QMediaMetaData::ContributingArtist)},
            {"album", d.stringValue(QMediaMetaData::AlbumTitle)},
            {"duration", std::max({m_probe.duration(), qint64(d.value(QMediaMetaData::Duration).toLongLong()),
                                  qint64(m_meta[path].toObject()["duration"].toInteger())})}, {"cover", cover}};
        m_probing.clear();
        save(); emit changed();
        probeNext();
        });
    }, Qt::QueuedConnection);
    for (const QString &p : m_library) if (!m_meta.contains(p)) m_pending << p;
    probeNext();
    m_player.setAudioOutput(&m_output);
    m_output.setVolume(0.7f);
    connect(&m_player, &QMediaPlayer::metaDataChanged, this, &Player::changed);
    connect(&m_player, &QMediaPlayer::durationChanged, this, [this](qint64 ms) { // some backends only know it once playing
        if (ms <= 0 || !m_library.contains(m_current)) return;
        QJsonObject m = m_meta[m_current].toObject();
        if (m["duration"].toInteger() == ms) return;
        m["duration"] = ms; m_meta[m_current] = m;
        save(); emit changed();
    });
    connect(&m_player, &QMediaPlayer::positionChanged, this, &Player::timeChanged);
    connect(&m_player, &QMediaPlayer::durationChanged, this, &Player::timeChanged);
    connect(&m_player, &QMediaPlayer::playbackStateChanged, this, &Player::changed);
    connect(&m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus s) {
        if (s == QMediaPlayer::EndOfMedia) next(true);
    }, Qt::QueuedConnection);
    connect(&m_player, &QMediaPlayer::errorOccurred, this, [this] { m_error = "Dosya çalınamadı."; emit changed(); });
}
void Player::save() const {
    QJsonObject lists;
    for (auto it = m_lists.cbegin(); it != m_lists.cend(); ++it) lists[it.key()] = QJsonArray::fromStringList(it.value());
    const QJsonObject o{{"library", QJsonArray::fromStringList(m_library)},
                        {"favorites", QJsonArray::fromStringList(m_favorites)},
                        {"recent", QJsonArray::fromStringList(m_recent)},
                        {"playlists", lists}, {"meta", m_meta}, {"accent", m_accent}};
    QDir().mkpath(QFileInfo(m_file).path());
    QSaveFile f(m_file);
    if (f.open(QIODevice::WriteOnly)) { f.write(QJsonDocument(o).toJson()); f.commit(); }
}
void Player::probeNext() {
    if (!m_probing.isEmpty()) return;
    while (!m_pending.isEmpty()) {
        const QString p = m_pending.takeFirst();
        if (!QFileInfo::exists(p)) continue;
        m_probing = p;
        m_probe.setSource(QUrl::fromLocalFile(p));
        return;
    }
}
QStringList Player::visible() const {
    const QStringList base = m_view == "fav" ? m_favorites : m_view == "recent" ? m_recent
        : m_view.startsWith("list:") ? m_lists.value(m_view.mid(5)) : m_library;
    QStringList out;
    for (const QString &p : base) {
        const QJsonObject m = m_meta[p].toObject();
        const QString text = QFileInfo(p).completeBaseName() + " " + m["title"].toString() + " "
            + m["artist"].toString() + " " + m["album"].toString();
        if (text.contains(m_query, Qt::CaseInsensitive)) out << p;
    }
    return out;
}
QVariantList Player::tracks() const {
    QVariantList out;
    for (const QString &p : visible()) {
        const QJsonObject m = m_meta[p].toObject();
        QString title = m["title"].toString(), cover = m["cover"].toString();
        if (title.isEmpty()) title = QFileInfo(p).completeBaseName();
        QStringList info{m["artist"].toString(), m["album"].toString()};
        info.removeAll(QString());
        const qint64 sec = m["duration"].toInteger() / 1000;
        if (sec > 0) info << QString("%1:%2").arg(sec / 60).arg(sec % 60, 2, 10, QChar('0'));
        if (!QFileInfo::exists(p)) info = {"Dosya bulunamadı (taşınmış veya silinmiş)"};
        out << QVariantMap{{"path", p}, {"title", title}, {"info", info.join("  •  ")},
                           {"cover", cover.isEmpty() ? QString() : QUrl::fromLocalFile(cover).toString()},
                           {"fav", m_favorites.contains(p)}};
    }
    return out;
}
QString Player::title() const { return m_current.isEmpty() ? QString() : QFileInfo(m_current).completeBaseName(); }
QString Player::songTitle() const {
    const QString tag = m_player.metaData().stringValue(QMediaMetaData::Title);
    if (!tag.isEmpty()) return tag;
    const int i = title().indexOf(" - ");
    return i < 0 ? title() : title().mid(i + 3);
}
QString Player::artist() const {
    const QString tag = m_player.metaData().stringValue(QMediaMetaData::ContributingArtist);
    if (!tag.isEmpty()) return tag;
    const int i = title().indexOf(" - ");
    return i < 0 ? QString() : title().left(i);
}
QString Player::lyrics() const { // reads "<song>.lrc" or "<song>.txt" next to the audio file
    if (m_current.isEmpty()) return {};
    const QFileInfo i(m_current);
    for (const char *ext : {".lrc", ".txt"}) {
        QFile f(i.path() + "/" + i.completeBaseName() + ext);
        if (f.open(QIODevice::ReadOnly)) return QString::fromUtf8(f.read(65536));
    }
    return {};
}
void Player::addFiles(const QList<QUrl> &urls) {
    QStringList found;
    for (const QUrl &u : urls) {
        const QString p = u.toLocalFile();
        if (p.isEmpty()) continue;
        if (QFileInfo(p).isDir()) {
            QDirIterator it(p, QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) found << it.next();
        } else found << p;
    }
    std::sort(found.begin(), found.end());
    int added = 0, skipped = 0;
    for (const QString &p : found) {
        const QFileInfo f(p);
        if (!kAudio.contains(f.suffix().toLower()) || !f.exists()) continue;
        const bool duplicate = std::any_of(m_library.cbegin(), m_library.cend(), [&](const QString &other) {
            const QFileInfo o(other);
            return other == p || (o.fileName() == f.fileName() && o.size() == f.size());
        });
        if (duplicate) { ++skipped; continue; }
        m_library << p; m_pending << p; ++added;
    }
    m_error = QString("%1 şarkı eklendi, %2 yinelenen atlandı.").arg(added).arg(skipped);
    save(); emit changed();
    probeNext();
}
void Player::addFolder(const QUrl &folder) { addFiles({folder}); }
void Player::toggleFavoritePath(const QString &path) {
    if (path.isEmpty()) return;
    if (!m_favorites.removeOne(path)) m_favorites << path;
    save(); emit changed();
}
void Player::remove(const QString &path) {
    m_library.removeAll(path); m_favorites.removeAll(path); m_recent.removeAll(path);
    m_queue.removeAll(path); m_pending.removeAll(path); m_meta.remove(path);
    for (QStringList &l : m_lists) l.removeAll(path);
    save(); emit changed();
}
void Player::play(const QString &path) {
    const QStringList shown = visible();
    if (shown.contains(path)) m_queue = shown;
    m_current = path; m_error.clear();
    m_recent.removeAll(path); m_recent.prepend(path);
    while (m_recent.size() > 50) m_recent.removeLast();
    m_player.setSource(QUrl()); // restart even if it is the same file
    m_player.setSource(QUrl::fromLocalFile(path));
    m_player.play();
    save(); emit changed();
}
void Player::toggle() {
    if (m_current.isEmpty()) { const QStringList s = visible(); if (!s.isEmpty()) play(s.first()); return; }
    if (playing()) m_player.pause(); else m_player.play();
}
void Player::next(bool automatic) {
    if (m_queue.isEmpty()) return;
    if (automatic && m_repeat == 2) return play(m_current);
    int i = m_queue.indexOf(m_current);
    if (m_shuffle && m_queue.size() > 1) {
        int r = QRandomGenerator::global()->bounded(int(m_queue.size()) - 1);
        i = r >= i ? r + 1 : r;
    } else if (++i >= m_queue.size()) {
        if (automatic && m_repeat == 0) return;
        i = 0;
    }
    play(m_queue[i]);
}
void Player::previous() {
    if (position() > 3000) return seek(0);
    if (m_queue.isEmpty()) return;
    const int i = m_queue.indexOf(m_current);
    play(m_queue[i <= 0 ? m_queue.size() - 1 : i - 1]);
}
void Player::toggleFavorite() { toggleFavoritePath(m_current); }
void Player::addToPlaylist(const QString &name, const QString &path) {
    const QString n = name.trimmed(), song = path.isEmpty() ? m_current : path;
    if (n.isEmpty()) return;
    QStringList &l = m_lists[n];
    if (!song.isEmpty() && !l.contains(song)) l << song;
    save(); emit changed();
}
