#ifndef MEMORY_MONITOR_H
#define MEMORY_MONITOR_H

#include <QObject>
#include <QString>

class MemoryMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString memoryUsage MEMBER m_memoryUsage NOTIFY memoryUsageChanged)
    Q_PROPERTY(qint64 memoryBytes MEMBER m_memoryBytes NOTIFY memoryBytesChanged)
    
public:
    explicit MemoryMonitor(QObject* parent = nullptr);
    
    Q_INVOKABLE QString getFormattedMemoryUsage();
    Q_INVOKABLE qint64 getMemoryBytes();
    Q_INVOKABLE void updateMemoryUsage();
    
signals:
    void memoryUsageChanged(const QString& usage);
    void memoryBytesChanged(qint64 bytes);
    
private:
    QString m_memoryUsage;
    qint64 m_memoryBytes;
    
    void refreshMemoryUsage();
};

#endif 

