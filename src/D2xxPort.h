#pragma once

#include <QtCore/QByteArray>
#include <QtCore/QString>
#include <memory>

namespace avm_emon::detail {

class D2xxPort {
public:
    D2xxPort(const QString &port, int timeoutMs);
    ~D2xxPort();
    void send(const QByteArray &frame);
    QByteArray read(int size);

private:
    struct Driver;
    std::unique_ptr<Driver> driver;
};

} // namespace avm_emon::detail
