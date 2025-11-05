#ifndef NETWORK_LISTENER_H
#define NETWORK_LISTENER_H

#include <QObject>
#include <QNetworkInformation>

class EventManager;

class NetworkListener : public QObject
{
    Q_OBJECT
    
public:
    explicit NetworkListener(EventManager* eventManager, QObject* parent = nullptr);
    ~NetworkListener() override;
    
    void start();
    void stop();
    bool isRunning() const { return m_isRunning; }
    
    Q_INVOKABLE QString getCurrentNetworkSSID() const;
    
private slots:
    void onReachabilityChanged(QNetworkInformation::Reachability reachability);
    void onIsBehindCaptivePortalChanged(bool isBehind);
    
private:
    EventManager* m_eventManager;
    QNetworkInformation* m_networkInfo;
    bool m_isRunning;
    QNetworkInformation::Reachability m_lastReachability;
    bool m_wasConnected;
};

#endif 

