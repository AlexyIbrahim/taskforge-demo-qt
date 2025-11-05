#ifndef TIME_LISTENER_H
#define TIME_LISTENER_H

#include <QObject>
#include <QTimer>
#include <QDateTime>
#include <QMap>

class EventManager;

class TimeListener : public QObject
{
    Q_OBJECT
    
public:
    explicit TimeListener(EventManager* eventManager, QObject* parent = nullptr);
    ~TimeListener() override;
    
    
    void start();
    void stop();
    
    
    enum IntervalType {
        Second,
        Minute,
        Hour,
        Day,
        Week,
        Month
    };
    
private slots:
    void checkTimeTriggers();
    
private:
    EventManager* m_eventManager;
    QTimer* m_checkTimer;
    QMap<QString, QDateTime> m_lastExecutionTimes; 
    
    bool shouldExecuteTrigger(const QString& triggerId, const QString& intervalType, int intervalValue, const QDateTime& now);
    void updateLastExecutionTime(const QString& triggerId, const QDateTime& time);
};

#endif 

