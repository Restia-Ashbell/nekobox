#include "SubscriptionService.hpp"

#include <QDateTime>
#include <QNetworkRequest>
#include <QUrl>

#include "profile/ProfileFilter.hpp"
#include "profile/ProfileManager.hpp"
#include "subscription/SubscriptionParser.hpp"

namespace NekoGui_sub {

    SubscriptionService *subService = new SubscriptionService;

    SubscriptionService::SubscriptionService() {
        m_autoUpdateTimer.setInterval(60 * 60 * 1000);
        connect(&m_autoUpdateTimer, &QTimer::timeout, this, &SubscriptionService::checkAutoUpdate);
    }

    bool SubscriptionService::isUpdating(int gid) const {
        return m_inflight.contains(gid);
    }

    void SubscriptionService::startUpdate(const std::shared_ptr<NekoGui::Group> &group) {
        m_inflight.insert(group->id);
        emit updateStarted(group->id);
        MW_show_log(">>>>>>>> " + QObject::tr("Requesting subscription: %1")
                                      .arg(group->name.isEmpty() ? group->url : group->name));
        sendUpdateRequest(group);
    }

    void SubscriptionService::updateGroup(int gid) {
        auto group = NekoGui::profileManager->GetGroup(gid);
        if (group == nullptr || group->url.isEmpty()) return;
        if (isUpdating(gid)) {
            MW_show_log(QObject::tr("The subscription is already being updated."));
            return;
        }

        startUpdate(group);
    }

    void SubscriptionService::updateAll() {
        for (auto gid: NekoGui::profileManager->groupsTabOrder) {
            auto g = NekoGui::profileManager->GetGroup(gid);
            if (g == nullptr || g->url.isEmpty()) continue;
            if (isUpdating(gid)) continue;

            startUpdate(g);
        }
    }

    void SubscriptionService::startAutoUpdate() {
        m_autoUpdateTimer.start();
        QTimer::singleShot(5000, this, &SubscriptionService::checkAutoUpdate);
    }

    void SubscriptionService::checkAutoUpdate() {
        const auto now = QDateTime::currentSecsSinceEpoch();
        for (auto gid: NekoGui::profileManager->groupsTabOrder) {
            auto g = NekoGui::profileManager->GetGroup(gid);
            if (g == nullptr || g->url.isEmpty()) continue;
            if (g->auto_update_interval <= 0) continue;
            if (isUpdating(gid)) continue;

            if (g->sub_last_update != 0 && now - g->sub_last_update < g->auto_update_interval * 3600) continue;

            startUpdate(g);
        }
    }

    void SubscriptionService::sendUpdateRequest(const std::shared_ptr<NekoGui::Group> &group) {
        QNetworkRequest request(QUrl(group->url));
        request.setTransferTimeout(10000);
        request.setHeader(QNetworkRequest::UserAgentHeader, NekoGui::dataStore->user_agent.isEmpty() ? UserAgent() : NekoGui::dataStore->user_agent);
        if (NekoGui::dataStore->sub_insecure) {
            QSslConfiguration ssl;
            ssl.setPeerVerifyMode(QSslSocket::PeerVerifyMode::VerifyNone);
            request.setSslConfiguration(ssl);
        }

        QNetworkReply *reply = networkManager.get(request);
        QObject::connect(reply, &QNetworkReply::finished, this, [this, group, reply] {
            reply->deleteLater();
            onUpdateReply(group, reply);
        });
    }

    void SubscriptionService::onUpdateReply(const std::shared_ptr<NekoGui::Group> &group, QNetworkReply *reply) {
        if (!isUpdating(group->id)) return; // 已被移除（理论上不会发生）

        if (group != NekoGui::profileManager->GetGroup(group->id)) {
            finish(group->id, {TaskStatus::Skipped, 0, 0, 0, QObject::tr("Group was already removed.")});
            return;
        }

        // 网络错误：保留旧节点并记录失败
        if (reply->error() != QNetworkReply::NetworkError::NoError) {
            auto report = UpdateReport{
                .status = TaskStatus::FailedNetwork,
                .message = QObject::tr("Requesting subscription %1 error: %2")
                               .arg(group->name, reply->errorString() + "\n" + reply->readAll()),
            };
            MW_show_log("<<<<<<<< " + report.message);
            finish(group->id, report);
            return;
        }

        // 成功：更新分组元信息（名称来自 Content-Disposition / info 解析自 Subscription-UserInfo）
        MW_show_log("<<<<<<<< " + QObject::tr("Subscription request finished: %1").arg(group->name));
        if (group->name.isEmpty()) {
            QString parsedName = SubscriptionParser::parseSubName(reply->rawHeader("Content-Disposition"));
            group->name = parsedName.isEmpty() ? QUrl(group->url).host() : parsedName;
        }
        group->info = reply->rawHeader("Subscription-UserInfo");

        applySubscription(group, reply->readAll().trimmed());
    }

    void SubscriptionService::applySubscription(const std::shared_ptr<NekoGui::Group> &group, const QString &content) {
        // 解析在主线程执行；普通订阅规模解析开销可忽略
        QStringList diag;
        auto nodes = SubscriptionParser::update(content, &diag);
        for (const auto &line: diag) {
            MW_show_log(QObject::tr("Subscription parse: %1").arg(line));
        }

        auto report = UpdateReport{.status = TaskStatus::Succeeded, .total = (int) nodes.count()};

        auto oldProfiles = NekoGui::profileManager->Profiles(group->id);

        // 空结果守卫：已有节点时绝不应用空结果（防止远端异常把订阅清空）
        if (nodes.isEmpty() && !oldProfiles.isEmpty()) {
            report.status = TaskStatus::FailedEmpty;
            report.message = QObject::tr("Empty subscription response; existing profiles are kept.");
            MW_show_log("<<<<<<<< " + report.message);
            group->Save();
            finish(group->id, report);
            return;
        }

        auto [oldCommon, newCommon, oldOnly, newOnly] = NekoGui::ProfileFilter::Diff(oldProfiles, nodes);

        QString notice_added, notice_deleted;
        for (const auto &ent: newOnly) {
            if (NekoGui::profileManager->AddProfile(ent, group->id)) {
                report.added++;
                notice_added += "[+] " + ent->bean->DisplayTypeAndName() + "\n";
            }
        }
        for (const auto &ent: oldOnly) {
            NekoGui::profileManager->DeleteProfile(ent->id);
            report.deleted++;
            notice_deleted += "[-] " + ent->bean->DisplayTypeAndName() + "\n";
        }

        // 按远端顺序重建分组 order
        group->order.clear();
        for (const auto &ent: nodes) {
            auto idx = newCommon.indexOf(ent);
            if (idx >= 0) {
                group->order.append(oldCommon[idx]->id);
            } else {
                group->order.append(ent->id);
            }
        }

        group->sub_last_update = QDateTime::currentSecsSinceEpoch();
        group->Save();

        QString change_text = report.added + report.deleted == 0
                                  ? QObject::tr("Nothing")
                                  : QObject::tr("Added %1 profiles:\n%2\nDeleted %3 profiles:\n%4")
                                        .arg(report.added)
                                        .arg(notice_added)
                                        .arg(report.deleted)
                                        .arg(notice_deleted);
        report.message = QObject::tr("Change of %1:").arg(group->name) + "\n" + change_text;
        MW_show_log("<<<<<<<< " + report.message);
        report.status = report.added + report.deleted == 0 ? TaskStatus::NoChange : TaskStatus::Succeeded;
        finish(group->id, report);
    }

    void SubscriptionService::applyImport(const QString &content) {
        QStringList diag;
        auto nodes = SubscriptionParser::update(content, &diag);
        for (const auto &line: diag) {
            MW_show_log(QObject::tr("Subscription parse: %1").arg(line));
        }

        UpdateReport report;

        if (nodes.isEmpty()) {
            report.status = TaskStatus::FailedParse;
            report.message = QObject::tr("No usable profile found in the input.");
        } else {
            report.status = TaskStatus::Succeeded;
            for (const auto &ent: nodes) {
                if (NekoGui::profileManager->AddProfile(ent, -1)) report.added++;
            }
            report.message = QObject::tr("Imported %1 profile(s)").arg(report.added);
        }
        MW_show_log("<<<<<<<< " + report.message);
        finish(-1, report);
    }

    void SubscriptionService::finish(int gid, const UpdateReport &report) {
        m_inflight.remove(gid);
        emit updateFinished(gid, report);
    }

} // namespace NekoGui_sub
