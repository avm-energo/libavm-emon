#pragma once

#include <libavm-emon/Types.h>

#include <QtCore/QByteArray>
#include <QtCore/QString>
#include <QtSerialPort/QSerialPort>
#include <memory>

namespace avm_emon::detail {

class Transport {
public:
    Transport(const QString &portName, LinkType linkType, int timeoutMs);
    ~Transport();

    Transport(const Transport &) = delete;
    Transport &operator=(const Transport &) = delete;

    // Send frame and read back exactly one response frame, using its
    // length field to know how many bytes to read.
    // Windows USB caps retries at one for reads and zero for writes.
    QByteArray request(const QByteArray &frame, int retries = 4);

private:
    QByteArray readExact(int n);

#ifdef Q_OS_WIN
    std::unique_ptr<class D2xxPort> m_usb;
#endif
    std::unique_ptr<QSerialPort> m_port;
    int m_timeoutMs;
};

} // namespace avm_emon::detail
