#include <libavm-emon/Device.h>
#include <QtCore/QCoreApplication>
#include <QtCore/QElapsedTimer>
#include <cstdio>

int main(int argc, char **argv) try
{
    QCoreApplication app(argc, argv);
    if (argc != 3) {
        std::fprintf(stderr, "Usage: usb_read_test PORT EXPECTED_SERIAL\n");
        return 1;
    }
    bool ok = false;
    const auto serial = QString::fromLocal8Bit(argv[2]).toUShort(&ok);
    if (!ok)
        return 1;
    avm_emon::Device meter(QString::fromLocal8Bit(argv[1]), avm_emon::LinkType::Usb);
    for (int i = 0; i < 2; ++i) {
        meter.connectDevice();
        auto info = meter.getDeviceInfo();
        if (info.serialNumber != serial)
            return 2;
        auto limits = meter.getSupportedLimits();
        std::fprintf(stderr, "serial=%u voltage=%d current=%d\n", unsigned(serial),
            int(limits.voltage.size()), int(limits.currentTransformer.size()));
        if (limits.voltage.isEmpty() || limits.currentTransformer.isEmpty())
            return 3;
        if (!i)
            meter.disconnectDevice();
    }
    std::puts("sample,elapsed_ms");
    for (int i = 1; i <= 100; ++i) {
        QElapsedTimer timer;
        timer.start();
        meter.getAnalogInputs();
        std::printf("%d,%lld\n", i, timer.elapsed());
        std::fflush(stdout);
    }
    meter.disconnectDevice();
    return meter.isConnected() ? 4 : 0;
} catch (const std::exception &error) {
    std::fprintf(stderr, "%s\n", error.what());
    return 1;
}
