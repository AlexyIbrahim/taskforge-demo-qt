#include "memory_monitor.h"
#include "src/core/utils/logger.h"
#include <QProcess>
#include <QStringList>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>

#ifdef Q_OS_MACOS
#include <mach/mach.h>
#include <mach/task_info.h>
#include <mach/task.h>
#endif

#ifdef Q_OS_LINUX
#include <unistd.h>
#include <sys/resource.h>
#endif

#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#endif

MemoryMonitor::MemoryMonitor(QObject* parent)
    : QObject(parent)
    , m_memoryUsage("0 MB")
    , m_memoryBytes(0)
{
    updateMemoryUsage();
}

QString MemoryMonitor::getFormattedMemoryUsage()
{
    return m_memoryUsage;
}

qint64 MemoryMonitor::getMemoryBytes()
{
    return m_memoryBytes;
}

void MemoryMonitor::updateMemoryUsage()
{
    refreshMemoryUsage();
}

void MemoryMonitor::refreshMemoryUsage()
{
    qint64 bytes = 0;
    
#ifdef Q_OS_MACOS
    
    struct task_basic_info info;
    mach_msg_type_number_t size = sizeof(info);
    kern_return_t kerr = task_info(mach_task_self(), TASK_BASIC_INFO, (task_info_t)&info, &size);
    
    if (kerr == KERN_SUCCESS) {
        bytes = info.resident_size;
    }
#endif

#ifdef Q_OS_LINUX
    
    QFile file("/proc/self/status");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            QString line = in.readLine();
            if (line.startsWith("VmRSS:")) {
                QStringList parts = line.split(QRegularExpression("\\s+"));
                if (parts.size() >= 3) {
                    qint64 value = parts[1].toLongLong();
                    QString unit = parts[2];
                    
                    if (unit == "kB") {
                        bytes = value * 1024;
                    } else if (unit == "MB") {
                        bytes = value * 1024 * 1024;
                    } else if (unit == "GB") {
                        bytes = value * 1024 * 1024 * 1024;
                    } else {
                        bytes = value;
                    }
                    break;
                }
            }
        }
        file.close();
    }
#endif

#ifdef Q_OS_WIN
    
    PROCESS_MEMORY_COUNTERS_EX pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
        bytes = pmc.WorkingSetSize;
    }
#endif

    m_memoryBytes = bytes;
    
    
    double mb = bytes / (1024.0 * 1024.0);
    if (mb < 1024) {
        m_memoryUsage = QString::number(mb, 'f', 1) + " MB";
    } else {
        double gb = mb / 1024.0;
        m_memoryUsage = QString::number(gb, 'f', 2) + " GB";
    }
    
    emit memoryUsageChanged(m_memoryUsage);
    emit memoryBytesChanged(m_memoryBytes);
}

