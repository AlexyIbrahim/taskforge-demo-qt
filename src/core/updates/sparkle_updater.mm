#include "sparkle_updater.h"

#ifdef Q_OS_MACOS

#import <Sparkle/Sparkle.h>
#include "src/core/app/version.h"
#include <QDebug>

@interface SparkleUpdaterDelegate : NSObject <SPUUpdaterDelegate>
@property (nonatomic, assign) SparkleUpdater* qtUpdater;
@end

@implementation SparkleUpdaterDelegate

- (void)updater:(SPUUpdater *)updater didFindValidUpdate:(SUAppcastItem *)item {
    if (self.qtUpdater) {
        QString version = QString::fromNSString(item.versionString);
        QString notes = QString::fromNSString(item.itemDescription ?: @"");
        emit self.qtUpdater->updateAvailable(version, notes);
    }
}

- (void)updaterDidNotFindUpdate:(SPUUpdater *)updater {
    if (self.qtUpdater) {
        emit self.qtUpdater->updateCheckComplete(false);
    }
}

- (void)updater:(SPUUpdater *)updater didFinishUpdateCycleForUpdateCheck:(SPUUpdateCheck)updateCheck error:(NSError *)error {
    if (self.qtUpdater) {
        if (error) {
            QString errorMsg = QString::fromNSString(error.localizedDescription);
            emit self.qtUpdater->updateCheckFailed(errorMsg);
        } else {
            emit self.qtUpdater->updateCheckComplete(updateCheck == SPUUpdateCheckUpdates);
        }
    }
}

@end

SparkleUpdater::SparkleUpdater(QObject *parent)
    : QObject(parent)
    , m_updater(nullptr)
    , m_updaterDelegate(nullptr)
{
}

SparkleUpdater::~SparkleUpdater()
{
    if (m_updaterDelegate) {
        SparkleUpdaterDelegate* delegate = (__bridge_transfer SparkleUpdaterDelegate*)m_updaterDelegate;
        delegate = nil;
    }
    
    if (m_updater) {
        SPUUpdater* updater = (__bridge_transfer SPUUpdater*)m_updater;
        updater = nil;
    }
}

void SparkleUpdater::initialize()
{
    qDebug() << "SparkleUpdater: Initializing Sparkle framework";
    
    @autoreleasepool {
        NSError* error = nil;
        SPUStandardUpdaterController* controller = [[SPUStandardUpdaterController alloc] initWithUpdaterDelegate:nil userDriverDelegate:nil];
        
        if (error) {
            qWarning() << "SparkleUpdater: Failed to initialize:" << QString::fromNSString(error.localizedDescription);
            return;
        }
        
        
        [controller startUpdater];
        
        SPUUpdater* updater = controller.updater;
        m_updater = (__bridge_retained void*)updater;
        
        
        SparkleUpdaterDelegate* delegate = [[SparkleUpdaterDelegate alloc] init];
        delegate.qtUpdater = this;
        m_updaterDelegate = (__bridge_retained void*)delegate;
        
        
        NSString* feedURL = [NSString stringWithUTF8String:UPDATE_FEED_URL_MACOS];
        [updater setFeedURL:[NSURL URLWithString:feedURL]];
        
        
        [updater setAutomaticallyChecksForUpdates:YES];
        [updater setAutomaticallyDownloadsUpdates:NO];  
        
        qDebug() << "SparkleUpdater: Initialized successfully with feed URL:" << UPDATE_FEED_URL_MACOS;
    }
}

void SparkleUpdater::checkForUpdates()
{
    qDebug() << "SparkleUpdater: Checking for updates (with UI)";
    
    if (!m_updater) {
        qWarning() << "SparkleUpdater: Not initialized";
        emit updateCheckFailed("Updater not initialized");
        return;
    }
    
    @autoreleasepool {
        SPUUpdater* updater = (__bridge SPUUpdater*)m_updater;
        [updater checkForUpdates];
    }
}

void SparkleUpdater::checkForUpdatesInBackground()
{
    qDebug() << "SparkleUpdater: Checking for updates (background)";
    
    if (!m_updater) {
        qWarning() << "SparkleUpdater: Not initialized";
        return;
    }
    
    @autoreleasepool {
        SPUUpdater* updater = (__bridge SPUUpdater*)m_updater;
        [updater checkForUpdatesInBackground];
    }
}

void SparkleUpdater::setAutomaticCheckInterval(int hours)
{
    if (!m_updater) {
        return;
    }
    
    @autoreleasepool {
        SPUUpdater* updater = (__bridge SPUUpdater*)m_updater;
        NSTimeInterval interval = hours * 3600;  
        [updater setUpdateCheckInterval:interval];
    }
    
    qDebug() << "SparkleUpdater: Set check interval to" << hours << "hours";
}

#endif 

