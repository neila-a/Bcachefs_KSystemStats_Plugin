#include "usage_type.h"

UsageType::UsageType(uint64_t data, uint64_t fragmented)
    : m_data(data), m_fragmented(fragmented) {
}

UsageType UsageType::fromSectors(uint64_t sectors, uint64_t fragmented) {
    return { sectorsToBytes(sectors), sectorsToBytes(fragmented) };
}

QDebug& operator<<(QDebug& debug, const UsageType& usage) {
    QDebugStateSaver saver(debug);
    debug.nospace() << "data=" << static_cast<qulonglong>(usage.m_data)
        << " fragmented=" << static_cast<qulonglong>(usage.m_fragmented);
    return debug;
}
