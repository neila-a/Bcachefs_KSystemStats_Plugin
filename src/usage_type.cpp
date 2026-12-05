module;

#include <cstdint>
#include <QDebug>

export module UsageType;

export inline uint64_t sectorsToBytes(uint64_t sectors) {
    return sectors << 9;
}

export class UsageType {
public:
    UsageType() = default;
    UsageType(uint64_t data, uint64_t fragmented)
        : m_data(data), m_fragmented(fragmented) {
    }

    static UsageType fromSectors(uint64_t sectors, uint64_t fragmented) {
        return { sectorsToBytes(sectors), sectorsToBytes(fragmented) };
    }

    [[nodiscard]] uint64_t data() const { return m_data; }
    [[nodiscard]] uint64_t fragmented() const { return m_fragmented; }

    friend QDebug& operator<<(QDebug& debug, const UsageType& usage) {
        QDebugStateSaver saver(debug);
        debug.nospace() << "data=" << static_cast<qulonglong>(usage.data())
            << " fragmented=" << static_cast<qulonglong>(usage.fragmented());
        return debug;
    }

private:
    uint64_t m_data = 0;
    uint64_t m_fragmented = 0;
};


