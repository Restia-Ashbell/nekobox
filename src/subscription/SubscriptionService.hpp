#pragma once

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSet>
#include <QString>
#include <QTimer>

#include "profile/Group.hpp"

namespace NekoGui_sub {

    enum class TaskStatus {
        Succeeded,
        NoChange,
        FailedNetwork,
        FailedParse,
        FailedEmpty,
        Skipped
    };

    struct UpdateReport {
        TaskStatus status = TaskStatus::Succeeded;
        int added = 0;
        int deleted = 0;
        int total = 0;
        QString message;
    };

    class SubscriptionService : public QObject {
        Q_OBJECT

    public:
        SubscriptionService();

        void updateGroup(int gid);

        void updateAll();

        void startAutoUpdate();

        void applyImport(const QString &content);

        bool isUpdating(int gid) const;

        QNetworkAccessManager networkManager;

    signals:
        void updateStarted(int gid);

        void updateFinished(int gid, const UpdateReport &report);

    private:
        QSet<int> m_inflight;
        QTimer m_autoUpdateTimer;

        void startUpdate(const std::shared_ptr<NekoGui::Group> &group);

        void checkAutoUpdate();

        void sendUpdateRequest(const std::shared_ptr<NekoGui::Group> &group);

        void onUpdateReply(const std::shared_ptr<NekoGui::Group> &group, QNetworkReply *reply);

        void applySubscription(const std::shared_ptr<NekoGui::Group> &group, const QString &content);

        void finish(int gid, const UpdateReport &report);
    };

    extern SubscriptionService *subService;

} // namespace NekoGui_sub
