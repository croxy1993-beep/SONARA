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
#include <algorithm>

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
    }
    m_player.setAudioOutput(&m_output);
    m_output.setVolume(0.7f);
    connect(&m_player, &QMediaPlayer::metaDataChanged, this, &Player::changed);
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
                        {"playlists", lists}, {"accent", m_accent}};
    QDir().mkpath(QFileInfo(m_file).path());
    QSaveFile f(m_file);
    if (f.open(QIODevice::WriteOnly)) { f.write(QJsonDocument(o).toJson()); f.commit(); }
}
QStringList Player::visible() const {
    const QStringList base = m_view == "fav" ? m_favorites : m_view == "recent" ? m_recent
        : m_view.startsWith("list:") ? m_lists.value(m_view.mid(5)) : m_library;
    QStringList out;
    for (const QString &p : base)
        if (QFileInfo(p).completeBaseName().contains(m_query, Qt::CaseInsensitive)) out << p;
    return out;
}
QVariantList Player::tracks() const {
    QVariantList out;
    for (const QString &p : visible())
        out << QVariantMap{{"path", p}, {"title", QFileInfo(p).completeBaseName()}};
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
void Player::addFiles(const QList<QUrl> &files) {
    for (const QUrl &u : files) {
        const QString p = u.toLocalFile();
        if (kAudio.contains(QFileInfo(p).suffix().toLower()) && !m_library.contains(p)) m_library << p;
    }
    save(); emit changed();
}
void Player::addFolder(const QUrl &folder) {
    if (folder.toLocalFile().isEmpty()) return;
    QList<QUrl> found;
    QDirIterator it(folder.toLocalFile(), QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) found << QUrl::fromLocalFile(it.next());
    std::sort(found.begin(), found.end(), [](const QUrl &a, const QUrl &b) { return a.path() < b.path(); });
    addFiles(found);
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
void Player::toggleFavorite() {
    if (m_current.isEmpty()) return;
    if (!m_favorites.removeOne(m_current)) m_favorites << m_current;
    save(); emit changed();
}
void Player::addToPlaylist(const QString &name) {
    const QString n = name.trimmed();
    if (n.isEmpty()) return;
    QStringList &l = m_lists[n];
    if (!m_current.isEmpty() && !l.contains(m_current)) l << m_current;
    save(); emit changed();
}
