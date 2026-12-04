#pragma once

#include <cstdio>

#include <QHash>
#include <QString>

class MountTable {
public:
    MountTable();
    ~MountTable();

    MountTable(const MountTable&) = delete;
    MountTable& operator=(const MountTable&) = delete;

    [[nodiscard]] bool isValid() const { return m_handle != nullptr; }

    QHash<QString, QString> bcachefsMounts() const;

private:
    FILE* m_handle = nullptr;
};
