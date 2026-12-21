#include "D2xxPort.h"

#ifdef Q_OS_WIN
#include <libavm-emon/Exceptions.h>
#include <QtCore/QDebug>
#include <QtSerialPort/QSerialPortInfo>
#include <qt_windows.h>

namespace avm_emon::detail {
namespace {
QSerialPortInfo resolve(const QString &port)
{
    QSerialPortInfo match;
    for (const auto &info : QSerialPortInfo::availablePorts()) {
        if (port.compare(info.portName(), Qt::CaseInsensitive) != 0 &&
            port.compare(info.systemLocation(), Qt::CaseInsensitive) != 0)
            continue;
        if (!match.isNull())
            throw DeviceError(QStringLiteral("Ambiguous USB port %1").arg(port));
        match = info;
    }
    if (match.isNull() || match.vendorIdentifier() != 0x0403 || match.productIdentifier() != 0x6001 ||
        match.serialNumber().isEmpty() || match.description().contains(QStringLiteral("Dynamics"), Qt::CaseInsensitive))
        throw DeviceError(QStringLiteral("Expected a serial-numbered EMon FTDI adapter on %1").arg(port));
    return match;
}
} // namespace

// Classic D2XX ABI. Use the system DLL, without a link-time SDK dependency.
struct D2xxPort::Driver {
    HMODULE module = LoadLibraryExW(L"ftd2xx.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    HANDLE handle = nullptr;
    using Close = ULONG (WINAPI *)(HANDLE);
    Close close = nullptr;

    ~Driver()
    {
        if (handle && close && close(handle))
            qWarning("FT_Close failed");
        if (module)
            FreeLibrary(module);
    }

    template<typename Function>
    Function symbol(const char *name) const
    {
        auto address = GetProcAddress(module, name);
        if (!address)
            throw DeviceError(QStringLiteral("Missing D2XX function %1").arg(QLatin1String(name)));
        return reinterpret_cast<Function>(address);
    }

    template<typename... Args>
    void call(const char *name, Args... args) const
    {
        using Function = ULONG (WINAPI *)(Args...);
        const ULONG result = symbol<Function>(name)(args...);
        if (result)
            throw DeviceError(QStringLiteral("%1 failed (D2XX status %2)").arg(QLatin1String(name)).arg(result));
    }
};

D2xxPort::D2xxPort(const QString &port, int timeoutMs) : driver(std::make_unique<Driver>())
{
    if (timeoutMs <= 0)
        throw DeviceError(QStringLiteral("D2XX requires a positive read timeout"));
    const auto info = resolve(port);
    auto &d = *driver;
    if (!d.module)
        throw DeviceError(QStringLiteral("Cannot load system ftd2xx.dll. Install the FTDI D2XX driver."));
    d.close = d.symbol<Driver::Close>("FT_Close");
    // FTDI's Windows port instance can append the channel letter A to
    // the chip serial. Match against real D2XX identities, never by index.
    const auto instance = info.serialNumber().toLatin1();
    QByteArray serial;
    DWORD count = 0;
    d.call("FT_CreateDeviceInfoList", &count);
    for (DWORD i = 0; i < count; ++i) {
        DWORD flags = 0, type = 0, id = 0, location = 0;
        char number[64]{}, description[128]{};
        HANDLE existing = nullptr;
        d.call("FT_GetDeviceInfoDetail", i, &flags, &type, &id, &location,
               PVOID(number), PVOID(description), &existing);
        const QByteArray candidate(number);
        if (id != 0x04036001 || candidate.isEmpty() ||
            (candidate != instance && candidate + 'A' != instance))
            continue;
        if (!serial.isEmpty())
            throw DeviceError(QStringLiteral("Ambiguous D2XX identity for %1").arg(port));
        serial = candidate;
    }
    if (serial.isEmpty())
        throw DeviceError(QStringLiteral("No available D2XX adapter for %1").arg(port));
    d.call("FT_OpenEx", PVOID(serial.data()), DWORD(1), &d.handle); // FT_OPEN_BY_SERIAL_NUMBER
    const auto h = d.handle;
    LONG number = -1;
    d.call("FT_GetComPortNumber", h, &number);
    if (number < 1 || info.portName().compare(QStringLiteral("COM%1").arg(number), Qt::CaseInsensitive))
        throw DeviceError(QStringLiteral("D2XX handle does not match %1").arg(port));

    d.call("FT_SetBaudRate", h, DWORD(3000000));
    d.call("FT_SetDataCharacteristics", h, BYTE(8), BYTE(2), BYTE(0)); // 8N2
    d.call("FT_SetFlowControl", h, USHORT(0), BYTE(0), BYTE(0));
    d.call("FT_SetDtr", h);
    d.call("FT_SetRts", h);
    // A complete Mode 3 reply must fit one IN transfer including FTDI status bytes.
    d.call("FT_SetUSBParameters", h, DWORD(8192), DWORD(4096));
    d.call("FT_SetTimeouts", h, DWORD(timeoutMs), DWORD(1000));
}

D2xxPort::~D2xxPort() = default;

void D2xxPort::send(const QByteArray &frame)
{
    DWORD written = 0;
    driver->call("FT_Purge", driver->handle, DWORD(1)); // FT_PURGE_RX
    driver->call("FT_Write", driver->handle, PVOID(const_cast<char *>(frame.constData())),
                 DWORD(frame.size()), &written);
    if (written != frame.size())
        throw ProtocolError(QStringLiteral("Short D2XX request write"));
}

QByteArray D2xxPort::read(int size)
{
    QByteArray bytes(size, Qt::Uninitialized);
    DWORD received = 0;
    driver->call("FT_Read", driver->handle, PVOID(bytes.data()), DWORD(size), &received);
    bytes.resize(received);
    return bytes;
}
} // namespace avm_emon::detail
#endif
