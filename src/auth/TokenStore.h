#pragma once
#include <QString>
// Refresh token storage. Persisted only on Windows (encrypted with DPAPI); elsewhere kept in memory.
class TokenStore {
public:
    explicit TokenStore(QString path) : m_path(std::move(path)) {}
    void save(const QString &token);
    QString load() const;
    void clear();
private:
    QString m_path;
    QString m_memory;
};
