#include "auth/TokenStore.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#ifdef Q_OS_WIN
#include <windows.h>
#include <dpapi.h>
static QByteArray dpapi(const QByteArray &in, bool protect) {
    DATA_BLOB src{DWORD(in.size()), reinterpret_cast<BYTE *>(const_cast<char *>(in.data()))}, dst{};
    const BOOL ok = protect ? CryptProtectData(&src, nullptr, nullptr, nullptr, nullptr, 0, &dst)
                            : CryptUnprotectData(&src, nullptr, nullptr, nullptr, nullptr, 0, &dst);
    if (!ok) return {};
    QByteArray out(reinterpret_cast<char *>(dst.pbData), int(dst.cbData));
    LocalFree(dst.pbData);
    return out;
}
#endif
void TokenStore::save(const QString &token) {
    m_memory = token;
#ifdef Q_OS_WIN
    QDir().mkpath(QFileInfo(m_path).path());
    QSaveFile f(m_path);
    const QByteArray data = dpapi(token.toUtf8(), true);
    if (!data.isEmpty() && f.open(QIODevice::WriteOnly)) { f.write(data); f.commit(); }
#endif
}
QString TokenStore::load() const {
#ifdef Q_OS_WIN
    QFile f(m_path);
    if (f.open(QIODevice::ReadOnly)) return QString::fromUtf8(dpapi(f.readAll(), false));
#endif
    return m_memory;
}
void TokenStore::clear() { m_memory.clear(); QFile::remove(m_path); }
