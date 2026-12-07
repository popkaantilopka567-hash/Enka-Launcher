#pragma once
#include <QString>
#include <QSysInfo>

namespace Platform {

inline QString osName() {
#if defined(Q_OS_WIN)
    return QStringLiteral("windows");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("osx");
#else
    return QStringLiteral("linux");
#endif
}

inline QString cpuArch() { return QSysInfo::currentCpuArchitecture(); }
inline bool is64() { return cpuArch().contains(QLatin1String("64")); }

inline QString classpathSeparator() {
#if defined(Q_OS_WIN)
    return QStringLiteral(";");
#else
    return QStringLiteral(":");
#endif
}

inline QString javaBinary() {
#if defined(Q_OS_WIN)
    return QStringLiteral("java.exe");
#else
    return QStringLiteral("java");
#endif
}

} // namespace Platform
