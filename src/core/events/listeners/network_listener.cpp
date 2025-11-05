#include "network_listener.h"
#include "src/core/events/event_manager.h"
#include "src/core/utils/logger.h"
#include <QVariantMap>
#include <QDateTime>

#ifdef Q_OS_MAC
#include <QProcess>
#include <QRegularExpression>
#endif

#ifdef Q_OS_WIN
#include <windows.h>
#include <wlanapi.h>
#pragma comment(lib, "wlanapi.lib")
#endif

#ifdef Q_OS_LINUX
#include <QProcess>
#include <QRegularExpression>
#endif

NetworkListener::NetworkListener(EventManager* eventManager, QObject* parent)
    : QObject(parent)
    , m_eventManager(eventManager)
    , m_networkInfo(nullptr)
    , m_isRunning(false)
    , m_lastReachability(QNetworkInformation::Reachability::Unknown)
    , m_wasConnected(false)
{
}

NetworkListener::~NetworkListener()
{
    stop();
}

void NetworkListener::start()
{
    if (m_isRunning) {
        qWarning() << "NetworkListener is already running";
        return;
    }
    
    
    if (!QNetworkInformation::loadDefaultBackend()) {
        qWarning() << "Failed to load QNetworkInformation backend";
        qWarning() << "Available backends:" << QNetworkInformation::availableBackends();
        return;
    }
    
    m_networkInfo = QNetworkInformation::instance();
    if (!m_networkInfo) {
        qWarning() << "Failed to get QNetworkInformation instance";
        return;
    }
    
    
    connect(m_networkInfo, &QNetworkInformation::reachabilityChanged,
            this, &NetworkListener::onReachabilityChanged);
    
    if (m_networkInfo->supports(QNetworkInformation::Feature::CaptivePortal)) {
        connect(m_networkInfo, &QNetworkInformation::isBehindCaptivePortalChanged,
                this, &NetworkListener::onIsBehindCaptivePortalChanged);
    }
    
    
    m_lastReachability = m_networkInfo->reachability();
    m_wasConnected = (m_lastReachability == QNetworkInformation::Reachability::Online);
    
    m_isRunning = true;
    
    qLog("NetworkListener") << "Started";
    qLog("NetworkListener") << "Initial reachability:" << static_cast<int>(m_lastReachability);
    qLog("NetworkListener") << "Supports:" << m_networkInfo->supportedFeatures();
}

void NetworkListener::stop()
{
    if (!m_isRunning) {
        return;
    }
    
    if (m_networkInfo) {
        disconnect(m_networkInfo, nullptr, this, nullptr);
        m_networkInfo = nullptr;
    }
    
    m_isRunning = false;
    qLog("NetworkListener") << "Stopped";
}

void NetworkListener::onReachabilityChanged(QNetworkInformation::Reachability reachability)
{
    qLog("NetworkListener") << "Reachability changed:" << static_cast<int>(m_lastReachability) 
                           << "->" << static_cast<int>(reachability);
    
    bool wasConnected = (m_lastReachability == QNetworkInformation::Reachability::Online);
    bool isConnected = (reachability == QNetworkInformation::Reachability::Online);
    
    
    QVariantMap eventData;
    eventData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    eventData["previous_reachability"] = static_cast<int>(m_lastReachability);
    eventData["current_reachability"] = static_cast<int>(reachability);
    
    
    if (!wasConnected && isConnected) {
        
        qLog("NetworkListener") << "Network connected";
        eventData["event"] = "network_connected";
        eventData["mode"] = "connect";
        QString currentSSID = getCurrentNetworkSSID();
        if (!currentSSID.isEmpty()) {
            eventData["ssid"] = currentSSID;
        }
        m_eventManager->evaluateTrigger("network", eventData);
        
        m_eventManager->evaluateTrigger("network_connect", eventData);
    } else if (wasConnected && !isConnected) {
        
        qLog("NetworkListener") << "Network disconnected";
        eventData["event"] = "network_disconnected";
        eventData["mode"] = "disconnect";
        QString currentSSID = getCurrentNetworkSSID();
        if (!currentSSID.isEmpty()) {
            eventData["ssid"] = currentSSID;
        }
        m_eventManager->evaluateTrigger("network", eventData);
        
        m_eventManager->evaluateTrigger("network_disconnect", eventData);
    }
    
    m_lastReachability = reachability;
    m_wasConnected = isConnected;
}

void NetworkListener::onIsBehindCaptivePortalChanged(bool isBehind)
{
    qLog("NetworkListener") << "Behind captive portal:" << isBehind;
    
    if (isBehind) {
        QVariantMap eventData;
        eventData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
        eventData["event"] = "captive_portal_detected";
        eventData["is_behind_portal"] = isBehind;
        
        m_eventManager->evaluateTrigger("network_captive_portal", eventData);
    }
}

QString NetworkListener::getCurrentNetworkSSID() const
{
#ifdef Q_OS_MAC
    qLog("NetworkListener") << "Getting current network SSID...";
    
    
    QString wifiDevice;
    {
        QProcess listProcess;
        listProcess.start("networksetup", QStringList() << "-listallhardwareports");
        
        if (listProcess.waitForStarted(1000) && listProcess.waitForFinished(5000)) {
            QString output = QString::fromUtf8(listProcess.readAllStandardOutput());
            qLog("NetworkListener") << "networksetup listallhardwareports:" << output;
            QStringList lines = output.split('\n');
            
            for (int i = 0; i < lines.size(); i++) {
                if (lines[i].contains("Wi-Fi") || lines[i].contains("AirPort")) {
                    
                    if (i + 1 < lines.size()) {
                        QString deviceLine = lines[i + 1];
                        if (deviceLine.contains("Device:")) {
                            wifiDevice = deviceLine.split("Device:").last().trimmed();
                            qLog("NetworkListener") << "Found Wi-Fi device:" << wifiDevice;
                            
                            
                            QProcess getAirportProcess;
                            getAirportProcess.start("networksetup", QStringList() << "-getairportnetwork" << wifiDevice);
                            
                            if (getAirportProcess.waitForStarted(1000) && getAirportProcess.waitForFinished(5000)) {
                                QString airportOutput = QString::fromUtf8(getAirportProcess.readAllStandardOutput()).trimmed();
                                qLog("NetworkListener") << "networksetup getairportnetwork for" << wifiDevice << ":" << airportOutput;
                                
                                if (airportOutput.contains("Current Wi-Fi Network:") && !airportOutput.contains("not associated")) {
                                    QString ssid = airportOutput.split("Current Wi-Fi Network:").last().trimmed();
                                    if (!ssid.isEmpty()) {
                                        qLog("NetworkListener") << "Found SSID via networksetup:" << ssid;
                                        return ssid;
                                    }
                                }
                            }
                            break;
                        }
                    }
                }
            }
        }
    }
    
    
    {
        QStringList airportPaths = {
            "/System/Library/PrivateFrameworks/Apple80211.framework/Versions/Current/Resources/airport",
            "/usr/sbin/airport"
        };
        
        for (const QString& airportPath : airportPaths) {
            QFileInfo fileInfo(airportPath);
            if (!fileInfo.exists()) {
                qLog("NetworkListener") << "airport path does not exist:" << airportPath;
                continue;
            }
            
            QProcess airportProcess;
            airportProcess.start(airportPath, QStringList() << "-I");
            
            qLog("NetworkListener") << "Trying airport at:" << airportPath;
            if (airportProcess.waitForStarted(1000)) {
                if (airportProcess.waitForFinished(3000)) {
                    QString output = QString::fromUtf8(airportProcess.readAllStandardOutput()).trimmed();
                    QString error = QString::fromUtf8(airportProcess.readAllStandardError());
                    qLog("NetworkListener") << "airport output:" << output;
                    if (!error.isEmpty()) {
                        qLog("NetworkListener") << "airport error:" << error;
                    }
                    
                    QStringList lines = output.split('\n');
                    for (const QString& line : lines) {
                        QString trimmed = line.trimmed();
                        if (trimmed.startsWith("SSID:")) {
                            QString ssid = trimmed.mid(5).trimmed();
                            if (!ssid.isEmpty() && ssid != "<SSID Redacted>") {
                                qLog("NetworkListener") << "Found SSID via airport:" << ssid;
                                return ssid;
                            }
                        }
                    }
                } else {
                    qLog("NetworkListener") << "airport timeout";
                }
            } else {
                qLog("NetworkListener") << "Failed to start airport:" << airportProcess.errorString();
            }
        }
    }
    
    
    {
        QProcess listProcess;
        listProcess.start("networksetup", QStringList() << "-listallnetworkservices");
        
        if (listProcess.waitForStarted(1000) && listProcess.waitForFinished(5000)) {
            QString output = QString::fromUtf8(listProcess.readAllStandardOutput());
            qLog("NetworkListener") << "networksetup listallnetworkservices:" << output;
            
            QStringList lines = output.split('\n');
            QString wifiServiceName;
            
            for (const QString& line : lines) {
                QString trimmed = line.trimmed();
                
                if (trimmed.contains("Wi-Fi", Qt::CaseInsensitive) || 
                    trimmed.contains("AirPort", Qt::CaseInsensitive)) {
                    wifiServiceName = trimmed;
                    qLog("NetworkListener") << "Found Wi-Fi service name:" << wifiServiceName;
                    break;
                }
            }
            
            
            if (!wifiServiceName.isEmpty() && !wifiDevice.isEmpty()) {
                QProcess getAirportProcess;
                getAirportProcess.start("networksetup", QStringList() << "-getairportnetwork" << wifiDevice);
                
                if (getAirportProcess.waitForStarted(1000) && getAirportProcess.waitForFinished(5000)) {
                    QString output = QString::fromUtf8(getAirportProcess.readAllStandardOutput()).trimmed();
                    qLog("NetworkListener") << "networksetup getairportnetwork for" << wifiDevice << ":" << output;
                    
                    
                    if (output.contains("Current Wi-Fi Network:")) {
                        QString ssid = output.split("Current Wi-Fi Network:").last().trimmed();
                        if (!ssid.isEmpty() && !output.contains("not associated") && !ssid.contains(":")) {
                            
                            qLog("NetworkListener") << "Found SSID via networksetup getairportnetwork:" << ssid;
                            return ssid;
                        }
                    }
                }
            }
        }
    }
    
    
    {
        QProcess scutilProcess;
        scutilProcess.start("scutil", QStringList() << "--nc" << "list");
        
        if (scutilProcess.waitForStarted(1000) && scutilProcess.waitForFinished(5000)) {
            QString output = QString::fromUtf8(scutilProcess.readAllStandardOutput());
            qLog("NetworkListener") << "scutil list output:" << output;
            
            
            QStringList lines = output.split('\n');
            QString wifiService = "";
            
            for (const QString& line : lines) {
                QString trimmed = line.trimmed();
                
                
                if (trimmed.contains("Wi-Fi", Qt::CaseInsensitive) || 
                    trimmed.contains("AirPort", Qt::CaseInsensitive)) {
                    
                    QStringList parts = trimmed.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
                    
                    for (int i = 0; i < parts.size(); i++) {
                        QString part = parts[i];
                        
                        if (part.contains('-') && part.length() > 30) {
                            wifiService = part;
                            qLog("NetworkListener") << "Found Wi-Fi service:" << wifiService;
                            break;
                        }
                    }
                    if (!wifiService.isEmpty()) break;
                }
            }
            
            
            if (!wifiService.isEmpty()) {
                QProcess getServiceProcess;
                getServiceProcess.start("scutil", QStringList() << "--nc" << "show" << wifiService);
                
                if (getServiceProcess.waitForStarted(1000) && getServiceProcess.waitForFinished(5000)) {
                    QString serviceOutput = QString::fromUtf8(getServiceProcess.readAllStandardOutput());
                    qLog("NetworkListener") << "Service details:" << serviceOutput;
                    
                    
                    QStringList serviceLines = serviceOutput.split('\n');
                    for (const QString& line : serviceLines) {
                        QString trimmed = line.trimmed();
                        if (trimmed.startsWith("SSID:")) {
                            QString ssid = trimmed.mid(5).trimmed();
                            if (!ssid.isEmpty() && ssid != "<SSID Redacted>") {
                                qLog("NetworkListener") << "Found SSID via scutil:" << ssid;
                                return ssid;
                            }
                        }
                    }
                }
            }
        }
    }
    
    
    if (!wifiDevice.isEmpty()) {
        QProcess networksetupProcess;
        networksetupProcess.start("networksetup", QStringList() << "-getairportnetwork" << wifiDevice);
        
        if (networksetupProcess.waitForStarted(1000) && networksetupProcess.waitForFinished(5000)) {
            QString output = QString::fromUtf8(networksetupProcess.readAllStandardOutput()).trimmed();
            qLog("NetworkListener") << "networksetup output for" << wifiDevice << ":" << output;
            
            
            if (output.contains("Current Wi-Fi Network:") && !output.contains("not associated")) {
                QString ssid = output.split("Current Wi-Fi Network:").last().trimmed();
                if (!ssid.isEmpty()) {
                    qLog("NetworkListener") << "Found SSID:" << ssid;
                    return ssid;
                }
            }
        }
    }
    
    
    {
        QProcess systemProfilerProcess;
        systemProfilerProcess.start("system_profiler", QStringList() << "SPAirPortDataType" << "-xml");
        
        if (systemProfilerProcess.waitForStarted(1000)) {
            if (systemProfilerProcess.waitForFinished(3000)) {
                if (systemProfilerProcess.exitCode() == 0) {
                    QString output = QString::fromUtf8(systemProfilerProcess.readAllStandardOutput());
                    
                    
                    QRegularExpression reXML(QStringLiteral("<key>SSID_STR</key>\\s*<string>([^<]+)</string>"));
                    QRegularExpressionMatch matchXML = reXML.match(output);
                    if (matchXML.hasMatch()) {
                        QString ssid = matchXML.captured(1).trimmed();
                        if (!ssid.isEmpty() && ssid != "<SSID Redacted>") {
                            qLog("NetworkListener") << "Found SSID via system_profiler:" << ssid;
                            return ssid;
                        }
                    }
                }
            } else {
                qLog("NetworkListener") << "system_profiler timeout, killing...";
                systemProfilerProcess.kill();
                systemProfilerProcess.waitForFinished(1000);
            }
        }
    }
    
    qLog("NetworkListener") << "No SSID found";
    return QString();
    
#elif defined(Q_OS_WIN)
    
    HANDLE hClient = NULL;
    DWORD dwMaxClient = 2;
    DWORD dwCurVersion = 0;
    DWORD dwResult = 0;
    PWLAN_INTERFACE_INFO_LIST pIfList = NULL;
    PWLAN_INTERFACE_INFO pIfInfo = NULL;
    PWLAN_AVAILABLE_NETWORK_LIST pBssList = NULL;
    QString ssid;
    
    dwResult = WlanOpenHandle(dwMaxClient, NULL, &dwCurVersion, &hClient);
    if (dwResult != ERROR_SUCCESS) {
        qWarning() << "WlanOpenHandle failed with error:" << dwResult;
        return QString();
    }
    
    dwResult = WlanEnumInterfaces(hClient, NULL, &pIfList);
    if (dwResult != ERROR_SUCCESS) {
        qWarning() << "WlanEnumInterfaces failed with error:" << dwResult;
        WlanCloseHandle(hClient, NULL);
        return QString();
    }
    
    for (DWORD i = 0; i < pIfList->dwNumberOfItems; i++) {
        pIfInfo = (WLAN_INTERFACE_INFO*)&pIfList->InterfaceInfo[i];
        if (pIfInfo->isState == wlan_interface_state_connected) {
            dwResult = WlanGetAvailableNetworkList(hClient, &pIfInfo->InterfaceGuid,
                                                   WLAN_AVAILABLE_NETWORK_INCLUDE_ALL_MANUAL_HIDDEN_PROFILES,
                                                   NULL, &pBssList);
            if (dwResult == ERROR_SUCCESS && pBssList->dwNumberOfItems > 0) {
                
                for (DWORD j = 0; j < pBssList->dwNumberOfItems; j++) {
                    PWLAN_AVAILABLE_NETWORK pNetwork = &pBssList->Network[j];
                    if (pNetwork->dwFlags & WLAN_AVAILABLE_NETWORK_CONNECTED) {
                        ssid = QString::fromWCharArray(pNetwork->dot11Ssid.ucSSID, pNetwork->dot11Ssid.uSSIDLength);
                        break;
                    }
                }
            }
            if (pBssList) {
                WlanFreeMemory(pBssList);
                pBssList = NULL;
            }
            break;
        }
    }
    
    if (pIfList) {
        WlanFreeMemory(pIfList);
    }
    WlanCloseHandle(hClient, NULL);
    
    return ssid;
    
#elif defined(Q_OS_LINUX)
    
    QProcess process;
    
    
    process.start("iwgetid", QStringList() << "-r");
    if (process.waitForFinished(2000)) {
        if (process.exitCode() == 0) {
            QString result = process.readAllStandardOutput().trimmed();
            if (!result.isEmpty()) {
                return result;
            }
        }
    }
    
    
    process.start("nmcli", QStringList() << "-t" << "-f" << "active,ssid" << "dev" << "wifi");
    if (process.waitForFinished(2000)) {
        if (process.exitCode() == 0) {
            QString output = process.readAllStandardOutput();
            QRegularExpression re("^yes:(.+)$", QRegularExpression::MultilineOption);
            QRegularExpressionMatch match = re.match(output);
            if (match.hasMatch()) {
                return match.captured(1).trimmed();
            }
        }
    }
    
    return QString();
    
#else
    
    return QString();
#endif
}

