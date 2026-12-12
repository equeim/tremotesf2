// SPDX-FileCopyrightText: 2015-2025 Alexey Rochev
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "serversettings.h"

#include <QJsonObject>

#include "jsonutils.h"
#include "pathutils.h"
#include "rpc.h"
#include "stdutils.h"

using namespace Qt::StringLiterals;

namespace tremotesf {
    using namespace impl;

    namespace {
        constexpr auto downloadDirectoryKey = "download-dir"_L1;
        constexpr auto trashTorrentFilesKey = "trash-original-torrent-files"_L1;
        constexpr auto startAddedTorrentsKey = "start-added-torrents"_L1;
        constexpr auto renameIncompleteFilesKey = "rename-partial-files"_L1;
        constexpr auto incompleteDirectoryEnabledKey = "incomplete-dir-enabled"_L1;
        constexpr auto incompleteDirectoryKey = "incomplete-dir"_L1;

        constexpr auto ratioLimitedKey = "seedRatioLimited"_L1;
        constexpr auto ratioLimitKey = "seedRatioLimit"_L1;
        constexpr auto idleSeedingLimitedKey = "idle-seeding-limit-enabled"_L1;
        constexpr auto idleSeedingLimitKey = "idle-seeding-limit"_L1;

        constexpr auto downloadQueueEnabledKey = "download-queue-enabled"_L1;
        constexpr auto downloadQueueSizeKey = "download-queue-size"_L1;
        constexpr auto seedQueueEnabledKey = "seed-queue-enabled"_L1;
        constexpr auto seedQueueSizeKey = "seed-queue-size"_L1;
        constexpr auto idleQueueLimitedKey = "queue-stalled-enabled"_L1;
        constexpr auto idleQueueLimitKey = "queue-stalled-minutes"_L1;

        constexpr auto downloadSpeedLimitedKey = "speed-limit-down-enabled"_L1;
        constexpr auto downloadSpeedLimitKey = "speed-limit-down"_L1;
        constexpr auto uploadSpeedLimitedKey = "speed-limit-up-enabled"_L1;
        constexpr auto uploadSpeedLimitKey = "speed-limit-up"_L1;
        constexpr auto alternativeSpeedLimitsEnabledKey = "alt-speed-enabled"_L1;
        constexpr auto alternativeDownloadSpeedLimitKey = "alt-speed-down"_L1;
        constexpr auto alternativeUploadSpeedLimitKey = "alt-speed-up"_L1;
        constexpr auto alternativeSpeedLimitsScheduledKey = "alt-speed-time-enabled"_L1;
        constexpr auto alternativeSpeedLimitsBeginTimeKey = "alt-speed-time-begin"_L1;
        constexpr auto alternativeSpeedLimitsEndTimeKey = "alt-speed-time-end"_L1;
        constexpr auto alternativeSpeedLimitsDaysKey = "alt-speed-time-day"_L1;

        constexpr auto peerPortKey = "peer-port"_L1;
        constexpr auto randomPortEnabledKey = "peer-port-random-on-start"_L1;
        constexpr auto portForwardingEnabledKey = "port-forwarding-enabled"_L1;

        constexpr auto encryptionModeKey = "encryption"_L1;

        constexpr auto utpEnabledKey = "utp-enabled"_L1;
        constexpr auto pexEnabledKey = "pex-enabled"_L1;
        constexpr auto dhtEnabledKey = "dht-enabled"_L1;
        constexpr auto lpdEnabledKey = "lpd-enabled"_L1;
        constexpr auto maximumPeersPerTorrentKey = "peer-limit-per-torrent"_L1;
        constexpr auto maximumPeersGloballyKey = "peer-limit-global"_L1;

        constexpr auto alternativeSpeedLimitsDaysMapper = EnumMapper(
            std::array{
                // (1 << 0)
                EnumMapping(ServerSettingsData::AlternativeSpeedLimitsDays::Sunday, 1),
                // (1 << 1)
                EnumMapping(ServerSettingsData::AlternativeSpeedLimitsDays::Monday, 2),
                // (1 << 2)
                EnumMapping(ServerSettingsData::AlternativeSpeedLimitsDays::Tuesday, 4),
                // (1 << 3)
                EnumMapping(ServerSettingsData::AlternativeSpeedLimitsDays::Wednesday, 8),
                // (1 << 4)
                EnumMapping(ServerSettingsData::AlternativeSpeedLimitsDays::Thursday, 16),
                // (1 << 5)
                EnumMapping(ServerSettingsData::AlternativeSpeedLimitsDays::Friday, 32),
                // (1 << 6)
                EnumMapping(ServerSettingsData::AlternativeSpeedLimitsDays::Saturday, 64),
                // (Monday | Tuesday | Wednesday | Thursday | Friday)
                EnumMapping(ServerSettingsData::AlternativeSpeedLimitsDays::Weekdays, 62),
                // (Sunday | Saturday)
                EnumMapping(ServerSettingsData::AlternativeSpeedLimitsDays::Weekends, 65),
                // (Weekdays | Weekends)
                EnumMapping(ServerSettingsData::AlternativeSpeedLimitsDays::All, 127),
            }
        );

        constexpr auto encryptionModeMapper = EnumMapper(
            std::array{
                EnumMapping(ServerSettingsData::EncryptionMode::Allowed, "tolerated"_L1),
                EnumMapping(ServerSettingsData::EncryptionMode::Preferred, "preferred"_L1),
                EnumMapping(ServerSettingsData::EncryptionMode::Required, "required"_L1)
            }
        );
    }

    bool ServerCapabilities::canRenameFiles() const { return (mRpcVersion >= 15); }

    bool ServerCapabilities::canShowFreeSpaceForPath() const { return (mRpcVersion >= 15); }

    bool ServerCapabilities::hasSessionIdFile() const { return (mRpcVersion >= 16); }

    bool ServerCapabilities::hasTableMode() const { return (mRpcVersion >= 16); }

    bool ServerCapabilities::hasTrackerListProperty() const { return (mRpcVersion >= 17); }

    bool ServerCapabilities::hasLabelsProperty() const { return (mRpcVersion >= 16); }

    ServerSettings::ServerSettings(Rpc* rpc, QObject* parent) : QObject(parent), mRpc(rpc) {}

    void ServerSettings::setAlternativeSpeedLimitsEnabled(bool enabled) {
        if (enabled != mData.alternativeSpeedLimitsEnabled) {
            mData.alternativeSpeedLimitsEnabled = enabled;
            mRpc->setSessionProperty(alternativeSpeedLimitsEnabledKey, mData.alternativeSpeedLimitsEnabled);
        }
    }

    void ServerSettings::update(const QJsonObject& serverSettings) {
        bool changed = false;

        mData.rpcVersion = serverSettings.value("rpc-version"_L1).toInt();
        mData.minimumRpcVersion = serverSettings.value("rpc-version-minimum"_L1).toInt();

        if (const auto newConfigDir = serverSettings.value("config-dir"_L1).toString();
            newConfigDir != mData.configDirectory) {
            mData.configDirectory = newConfigDir;
            // Transmission's config directory is likely located under 'C:\Users' on Windows
            // If config-dir somehow is an UNC path then we are out of luck - we can't reliably distinguish
            // between Unix path and Windows UNC path unless we already know the OS. And that's what we are trying to determine here
            mData.pathOs = isAbsoluteWindowsDOSFilePath(mData.configDirectory) ? PathOs::Windows : PathOs::Unix;
        }

        setChanged(
            mData.downloadDirectory,
            normalizePath(serverSettings.value(downloadDirectoryKey).toString(), mData.pathOs),
            changed
        );
        setChanged(mData.trashTorrentFiles, serverSettings.value(trashTorrentFilesKey).toBool(), changed);
        setChanged(mData.startAddedTorrents, serverSettings.value(startAddedTorrentsKey).toBool(), changed);
        setChanged(mData.renameIncompleteFiles, serverSettings.value(renameIncompleteFilesKey).toBool(), changed);
        setChanged(
            mData.incompleteDirectoryEnabled,
            serverSettings.value(incompleteDirectoryEnabledKey).toBool(),
            changed
        );
        setChanged(
            mData.incompleteDirectory,
            normalizePath(serverSettings.value(incompleteDirectoryKey).toString(), mData.pathOs),
            changed
        );

        setChanged(mData.ratioLimited, serverSettings.value(ratioLimitedKey).toBool(), changed);
        setChanged(mData.ratioLimit, serverSettings.value(ratioLimitKey).toDouble(), changed);
        setChanged(mData.idleSeedingLimited, serverSettings.value(idleSeedingLimitedKey).toBool(), changed);
        setChanged(mData.idleSeedingLimit, serverSettings.value(idleSeedingLimitKey).toInt(), changed);

        setChanged(mData.downloadQueueEnabled, serverSettings.value(downloadQueueEnabledKey).toBool(), changed);
        setChanged(mData.downloadQueueSize, serverSettings.value(downloadQueueSizeKey).toInt(), changed);
        setChanged(mData.seedQueueEnabled, serverSettings.value(seedQueueEnabledKey).toBool(), changed);
        setChanged(mData.seedQueueSize, serverSettings.value(seedQueueSizeKey).toInt(), changed);
        setChanged(mData.idleQueueLimited, serverSettings.value(idleQueueLimitedKey).toBool(), changed);
        setChanged(mData.idleQueueLimit, serverSettings.value(idleQueueLimitKey).toInt(), changed);

        setChanged(mData.downloadSpeedLimited, serverSettings.value(downloadSpeedLimitedKey).toBool(), changed);
        setChanged(mData.downloadSpeedLimit, serverSettings.value(downloadSpeedLimitKey).toInt(), changed);
        setChanged(mData.uploadSpeedLimited, serverSettings.value(uploadSpeedLimitedKey).toBool(), changed);
        setChanged(mData.uploadSpeedLimit, serverSettings.value(uploadSpeedLimitKey).toInt(), changed);
        setChanged(
            mData.alternativeSpeedLimitsEnabled,
            serverSettings.value(alternativeSpeedLimitsEnabledKey).toBool(),
            changed
        );
        setChanged(
            mData.alternativeDownloadSpeedLimit,
            serverSettings.value(alternativeDownloadSpeedLimitKey).toInt(),
            changed
        );
        setChanged(
            mData.alternativeUploadSpeedLimit,
            serverSettings.value(alternativeUploadSpeedLimitKey).toInt(),
            changed
        );
        setChanged(
            mData.alternativeSpeedLimitsScheduled,
            serverSettings.value(alternativeSpeedLimitsScheduledKey).toBool(),
            changed
        );
        setChanged(
            mData.alternativeSpeedLimitsBeginTime,
            QTime::fromMSecsSinceStartOfDay(serverSettings.value(alternativeSpeedLimitsBeginTimeKey).toInt() * 60000),
            changed
        );
        setChanged(
            mData.alternativeSpeedLimitsEndTime,
            QTime::fromMSecsSinceStartOfDay(serverSettings.value(alternativeSpeedLimitsEndTimeKey).toInt() * 60000),
            changed
        );
        setChanged(
            mData.alternativeSpeedLimitsDays,
            alternativeSpeedLimitsDaysMapper
                .fromJsonValue(serverSettings.value(alternativeSpeedLimitsDaysKey), alternativeDownloadSpeedLimitKey),
            changed
        );

        setChanged(mData.peerPort, serverSettings.value(peerPortKey).toInt(), changed);
        setChanged(mData.randomPortEnabled, serverSettings.value(randomPortEnabledKey).toBool(), changed);
        setChanged(mData.portForwardingEnabled, serverSettings.value(portForwardingEnabledKey).toBool(), changed);
        setChanged(
            mData.encryptionMode,
            encryptionModeMapper.fromJsonValue(serverSettings.value(encryptionModeKey), encryptionModeKey),
            changed
        );
        setChanged(mData.utpEnabled, serverSettings.value(utpEnabledKey).toBool(), changed);
        setChanged(mData.pexEnabled, serverSettings.value(pexEnabledKey).toBool(), changed);
        setChanged(mData.dhtEnabled, serverSettings.value(dhtEnabledKey).toBool(), changed);
        setChanged(mData.lpdEnabled, serverSettings.value(lpdEnabledKey).toBool(), changed);
        setChanged(mData.maximumPeersPerTorrent, serverSettings.value(maximumPeersPerTorrentKey).toInt(), changed);
        setChanged(mData.maximumPeersGlobally, serverSettings.value(maximumPeersGloballyKey).toInt(), changed);

        if (changed) {
            emit this->changed();
        }
    }

    void ServerSettings::save(ServerSettingsToSave changes) {
        QJsonObject properties{};

        if (changes.downloadDirectory) {
            mData.downloadDirectory = std::move(*changes.downloadDirectory);
            properties.insert(downloadDirectoryKey, mData.downloadDirectory);
        }
        if (changes.startAddedTorrents) {
            mData.startAddedTorrents = *changes.startAddedTorrents;
            properties.insert(startAddedTorrentsKey, mData.startAddedTorrents);
        }
        if (changes.renameIncompleteFiles) {
            mData.renameIncompleteFiles = *changes.renameIncompleteFiles;
            properties.insert(renameIncompleteFilesKey, mData.renameIncompleteFiles);
        }
        if (changes.incompleteDirectoryEnabled) {
            mData.incompleteDirectoryEnabled = *changes.incompleteDirectoryEnabled;
            properties.insert(incompleteDirectoryEnabledKey, mData.incompleteDirectoryEnabled);
        }
        if (changes.incompleteDirectory) {
            mData.incompleteDirectory = std::move(*changes.incompleteDirectory);
            properties.insert(incompleteDirectoryKey, mData.incompleteDirectory);
        }

        if (changes.ratioLimited) {
            mData.ratioLimited = *changes.ratioLimited;
            properties.insert(ratioLimitedKey, mData.ratioLimited);
        }
        if (changes.ratioLimit) {
            mData.ratioLimit = *changes.ratioLimit;
            properties.insert(ratioLimitKey, mData.ratioLimit);
        }
        if (changes.idleSeedingLimited) {
            mData.idleSeedingLimited = *changes.idleSeedingLimited;
            properties.insert(idleSeedingLimitedKey, mData.idleSeedingLimited);
        }
        if (changes.idleSeedingLimit) {
            mData.idleSeedingLimit = *changes.idleSeedingLimit;
            properties.insert(idleSeedingLimitKey, mData.idleSeedingLimit);
        }

        if (changes.downloadQueueEnabled) {
            mData.downloadQueueEnabled = *changes.downloadQueueEnabled;
            properties.insert(downloadQueueEnabledKey, mData.downloadQueueEnabled);
        }
        if (changes.downloadQueueSize) {
            mData.downloadQueueSize = *changes.downloadQueueSize;
            properties.insert(downloadQueueSizeKey, mData.downloadQueueSize);
        }
        if (changes.seedQueueEnabled) {
            mData.seedQueueEnabled = *changes.seedQueueEnabled;
            properties.insert(seedQueueEnabledKey, mData.seedQueueEnabled);
        }
        if (changes.seedQueueSize) {
            mData.seedQueueSize = *changes.seedQueueSize;
            properties.insert(seedQueueSizeKey, mData.seedQueueSize);
        }
        if (changes.idleQueueLimited) {
            mData.idleQueueLimited = *changes.idleQueueLimited;
            properties.insert(idleQueueLimitedKey, mData.idleQueueLimited);
        }
        if (changes.idleQueueLimit) {
            mData.idleQueueLimit = *changes.idleQueueLimit;
            properties.insert(idleQueueLimitKey, mData.idleQueueLimit);
        }

        if (changes.downloadSpeedLimited) {
            mData.downloadSpeedLimited = *changes.downloadSpeedLimited;
            properties.insert(downloadSpeedLimitedKey, mData.downloadSpeedLimited);
        }
        if (changes.downloadSpeedLimit) {
            mData.downloadSpeedLimit = *changes.downloadSpeedLimit;
            properties.insert(downloadSpeedLimitKey, mData.downloadSpeedLimit);
        }
        if (changes.uploadSpeedLimited) {
            mData.uploadSpeedLimited = *changes.uploadSpeedLimited;
            properties.insert(uploadSpeedLimitedKey, mData.uploadSpeedLimited);
        }
        if (changes.uploadSpeedLimit) {
            mData.uploadSpeedLimit = *changes.uploadSpeedLimit;
            properties.insert(uploadSpeedLimitKey, mData.uploadSpeedLimit);
        }
        if (changes.alternativeSpeedLimitsEnabled) {
            mData.alternativeSpeedLimitsEnabled = *changes.alternativeSpeedLimitsEnabled;
            properties.insert(alternativeSpeedLimitsEnabledKey, mData.alternativeSpeedLimitsEnabled);
        }
        if (changes.alternativeDownloadSpeedLimit) {
            mData.alternativeDownloadSpeedLimit = *changes.alternativeDownloadSpeedLimit;
            properties.insert(alternativeDownloadSpeedLimitKey, mData.alternativeDownloadSpeedLimit);
        }
        if (changes.alternativeUploadSpeedLimit) {
            mData.alternativeUploadSpeedLimit = *changes.alternativeUploadSpeedLimit;
            properties.insert(alternativeUploadSpeedLimitKey, mData.alternativeUploadSpeedLimit);
        }
        if (changes.alternativeSpeedLimitsScheduled) {
            mData.alternativeSpeedLimitsScheduled = *changes.alternativeSpeedLimitsScheduled;
            properties.insert(alternativeSpeedLimitsScheduledKey, mData.alternativeSpeedLimitsScheduled);
        }
        if (changes.alternativeSpeedLimitsBeginTime) {
            mData.alternativeSpeedLimitsBeginTime = *changes.alternativeSpeedLimitsBeginTime;
            properties.insert(
                alternativeSpeedLimitsBeginTimeKey,
                mData.alternativeSpeedLimitsBeginTime.msecsSinceStartOfDay() / 60000
            );
        }
        if (changes.alternativeSpeedLimitsEndTime) {
            mData.alternativeSpeedLimitsEndTime = *changes.alternativeSpeedLimitsEndTime;
            properties.insert(
                alternativeSpeedLimitsEndTimeKey,
                mData.alternativeSpeedLimitsEndTime.msecsSinceStartOfDay() / 60000
            );
        }
        if (changes.alternativeSpeedLimitsDays) {
            mData.alternativeSpeedLimitsDays = *changes.alternativeSpeedLimitsDays;
            properties.insert(
                alternativeSpeedLimitsDaysKey,
                alternativeSpeedLimitsDaysMapper.toJsonConstant(mData.alternativeSpeedLimitsDays)
            );
        }

        if (changes.peerPort) {
            mData.peerPort = *changes.peerPort;
            properties.insert(peerPortKey, mData.peerPort);
        }
        if (changes.randomPortEnabled) {
            mData.randomPortEnabled = *changes.randomPortEnabled;
            properties.insert(randomPortEnabledKey, mData.randomPortEnabled);
        }
        if (changes.portForwardingEnabled) {
            mData.portForwardingEnabled = *changes.portForwardingEnabled;
            properties.insert(portForwardingEnabledKey, mData.portForwardingEnabled);
        }
        if (changes.encryptionMode) {
            mData.encryptionMode = *changes.encryptionMode;
            properties.insert(encryptionModeKey, encryptionModeMapper.toJsonConstant(mData.encryptionMode));
        }
        if (changes.utpEnabled) {
            mData.utpEnabled = *changes.utpEnabled;
            properties.insert(utpEnabledKey, mData.utpEnabled);
        }
        if (changes.pexEnabled) {
            mData.pexEnabled = *changes.pexEnabled;
            properties.insert(pexEnabledKey, mData.pexEnabled);
        }
        if (changes.dhtEnabled) {
            mData.dhtEnabled = *changes.dhtEnabled;
            properties.insert(dhtEnabledKey, mData.dhtEnabled);
        }
        if (changes.lpdEnabled) {
            mData.lpdEnabled = *changes.lpdEnabled;
            properties.insert(lpdEnabledKey, mData.lpdEnabled);
        }
        if (changes.maximumPeersPerTorrent) {
            mData.maximumPeersPerTorrent = *changes.maximumPeersPerTorrent;
            properties.insert(maximumPeersPerTorrentKey, mData.maximumPeersPerTorrent);
        }
        if (changes.maximumPeersGlobally) {
            mData.maximumPeersGlobally = *changes.maximumPeersGlobally;
            properties.insert(maximumPeersGloballyKey, mData.maximumPeersGlobally);
        }

        if (!properties.isEmpty()) {
            emit changed();
            mRpc->setSessionProperties(std::move(properties));
        }
    }
}
