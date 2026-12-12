// SPDX-FileCopyrightText: 2015-2025 Alexey Rochev
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TREMOTESF_RPC_SERVERSETTINGS_H
#define TREMOTESF_RPC_SERVERSETTINGS_H

#include <optional>

#include <QObject>
#include <QTime>

#include "pathutils.h"

class QJsonObject;

namespace tremotesf {
    class Rpc;

    class ServerCapabilities {
    public:
        explicit ServerCapabilities(int rpcVersion) : mRpcVersion(rpcVersion) {}

        [[nodiscard]] bool canRenameFiles() const;
        [[nodiscard]] bool canShowFreeSpaceForPath() const;
        [[nodiscard]] bool hasSessionIdFile() const;
        [[nodiscard]] bool hasTableMode() const;
        [[nodiscard]] bool hasTrackerListProperty() const;
        [[nodiscard]] bool hasLabelsProperty() const;

    private:
        int mRpcVersion;
    };

    struct ServerSettingsData {
        Q_GADGET
    public:
        enum class AlternativeSpeedLimitsDays {
            Sunday,
            Monday,
            Tuesday,
            Wednesday,
            Thursday,
            Friday,
            Saturday,
            Weekdays,
            Weekends,
            All
        };
        Q_ENUM(AlternativeSpeedLimitsDays)

        enum class EncryptionMode { Allowed, Preferred, Required };
        Q_ENUM(EncryptionMode)

        [[nodiscard]] ServerCapabilities serverCapabilities() const { return ServerCapabilities(rpcVersion); }

        int rpcVersion = 0;
        int minimumRpcVersion = 0;

        QString configDirectory;
        PathOs pathOs = PathOs::Unix;

        QString downloadDirectory;
        bool startAddedTorrents = false;
        bool trashTorrentFiles = false;
        bool renameIncompleteFiles = false;
        bool incompleteDirectoryEnabled = false;
        QString incompleteDirectory;

        bool ratioLimited = false;
        double ratioLimit = 0.0;
        bool idleSeedingLimited = false;
        int idleSeedingLimit = 0;

        bool downloadQueueEnabled = false;
        int downloadQueueSize = 0;
        bool seedQueueEnabled = false;
        int seedQueueSize = 0;
        bool idleQueueLimited = false;
        int idleQueueLimit = 0;

        bool downloadSpeedLimited = false;
        int downloadSpeedLimit = 0;
        bool uploadSpeedLimited = false;
        int uploadSpeedLimit = 0;
        bool alternativeSpeedLimitsEnabled = false;
        int alternativeDownloadSpeedLimit = 0;
        int alternativeUploadSpeedLimit = 0;
        bool alternativeSpeedLimitsScheduled = false;
        QTime alternativeSpeedLimitsBeginTime;
        QTime alternativeSpeedLimitsEndTime;
        AlternativeSpeedLimitsDays alternativeSpeedLimitsDays{};

        int peerPort = 0;
        bool randomPortEnabled = false;
        bool portForwardingEnabled = false;
        EncryptionMode encryptionMode{};
        bool utpEnabled = false;
        bool pexEnabled = false;
        bool dhtEnabled = false;
        bool lpdEnabled = false;
        int maximumPeersPerTorrent = 0;
        int maximumPeersGlobally = 0;
    };

    struct ServerSettingsToSave {
        std::optional<QString> downloadDirectory;
        std::optional<bool> startAddedTorrents;
        std::optional<bool> renameIncompleteFiles;
        std::optional<bool> incompleteDirectoryEnabled;
        std::optional<QString> incompleteDirectory;

        std::optional<bool> ratioLimited;
        std::optional<double> ratioLimit;
        std::optional<bool> idleSeedingLimited;
        std::optional<int> idleSeedingLimit;

        std::optional<bool> downloadQueueEnabled;
        std::optional<int> downloadQueueSize;
        std::optional<bool> seedQueueEnabled;
        std::optional<int> seedQueueSize;
        std::optional<bool> idleQueueLimited;
        std::optional<int> idleQueueLimit;

        std::optional<bool> downloadSpeedLimited;
        std::optional<int> downloadSpeedLimit;
        std::optional<bool> uploadSpeedLimited;
        std::optional<int> uploadSpeedLimit;
        std::optional<bool> alternativeSpeedLimitsEnabled;
        std::optional<int> alternativeDownloadSpeedLimit;
        std::optional<int> alternativeUploadSpeedLimit;
        std::optional<bool> alternativeSpeedLimitsScheduled;
        std::optional<QTime> alternativeSpeedLimitsBeginTime;
        std::optional<QTime> alternativeSpeedLimitsEndTime;
        std::optional<ServerSettingsData::AlternativeSpeedLimitsDays> alternativeSpeedLimitsDays;

        std::optional<int> peerPort;
        std::optional<bool> randomPortEnabled;
        std::optional<bool> portForwardingEnabled;
        std::optional<ServerSettingsData::EncryptionMode> encryptionMode;
        std::optional<bool> utpEnabled;
        std::optional<bool> pexEnabled;
        std::optional<bool> dhtEnabled;
        std::optional<bool> lpdEnabled;
        std::optional<int> maximumPeersPerTorrent;
        std::optional<int> maximumPeersGlobally;
    };

    class ServerSettings final : public QObject {
        Q_OBJECT

    public:
        explicit ServerSettings(Rpc* rpc = nullptr, QObject* parent = nullptr);

        void setAlternativeSpeedLimitsEnabled(bool enabled);

        void update(const QJsonObject& serverSettings);
        void save(ServerSettingsToSave changes);

        [[nodiscard]] const ServerSettingsData& data() const { return mData; };

        [[nodiscard]] ServerCapabilities serverCapabilities() const { return mData.serverCapabilities(); }

    private:
        Rpc* mRpc;
        ServerSettingsData mData;

    signals:
        void changed();
    };
}

#endif // TREMOTESF_RPC_SERVERSETTINGS_H
