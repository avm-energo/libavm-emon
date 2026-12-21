#include "D2xxPort.h"
#include "Frame.h"
#include "Transport.h"
#include <libavm-emon/Exceptions.h>
#include <QtCore/QCoreApplication>
#include <cstdio>

using namespace avm_emon;
using namespace avm_emon::detail;

// Link a scripted port in place of D2xxPort.cpp. No driver or meter required.
static int sends;
static QList<QByteArray> replies;
struct D2xxPort::Driver {};
D2xxPort::D2xxPort(const QString &, int) {}
D2xxPort::~D2xxPort() = default;
void D2xxPort::send(const QByteArray &) { ++sends; }
QByteArray D2xxPort::read(int n)
{
    if (replies.isEmpty())
        return {};
    auto bytes = replies.takeFirst();
    if (bytes.size() > n)
        throw std::runtime_error("unexpected read size");
    return bytes;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    Transport t(QStringLiteral("mock"), LinkType::Usb, 3500);
    const auto request = buildRequest(3);
    auto response = buildRequest(0, QByteArray(4536, 'x'));
    replies = {response.left(4), response.mid(4, 100), response.left(4), response.mid(4)};
    if (parseResponse(t.request(request)).payload.size() != 4536 || sends != 2)
        return 1;
    for (auto mode : {Mode::ReadFram, Mode::CalcAll, Mode::SetLimits}) {
        sends = 0;
        try {
            t.request(buildRequest(static_cast<std::uint8_t>(mode)));
            return 2;
        } catch (const ProtocolError &) {
            if (sends != (mode == Mode::SetLimits ? 1 : 2))
                return 3;
        }
    }
    response[10] = 'y';
    replies = {response.left(4), response.mid(4)};
    try {
        parseResponse(t.request(request));
        return 4;
    } catch (const ProtocolError &e) {
        if (!e.message().contains(QStringLiteral("CRC mismatch")))
            return 5;
    }
    std::puts("PASS: short read recovery, retry limits, no repeated write, CRC rejection");
}
