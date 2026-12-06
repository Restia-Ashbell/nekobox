#include "ProfileManager.hpp"

#include <QDirListing>
#include <QFile>
#include <QMessageBox>

#include "protocol/Includes.hpp"

namespace NekoGui {

    ProfileManager *profileManager = new ProfileManager;

    ProfileManager::ProfileManager() {
        fn = "groups/pm.json";
    }

    void ProfileManager::LoadManager() {
        JsonStore::Load();
        // Load Groups
        groups.clear();
        for (const auto &entry: QDirListing("groups", {"*.json"}, QDirListing::IteratorFlag::FilesOnly)) {
            bool ok;
            int id = entry.completeBaseName().toInt(&ok);
            if (!ok) continue;
            auto ent = LoadGroup(entry.filePath());
            // Corrupted group?
            if (ent == nullptr) {
                DeleteGroup(id);
                continue;
            }
            groups[id] = ent;
            if (!groupsTabOrder.contains(id)) {
                groupsTabOrder << id;
            }
        }
        groupsTabOrder.removeIf([this](int k) { return !groups.contains(k); });
        // Load Proxys
        profiles.clear();
        for (const auto &entry: QDirListing("profiles", {"*.json"}, QDirListing::IteratorFlag::FilesOnly)) {
            bool ok;
            int id = entry.completeBaseName().toInt(&ok);
            if (!ok) continue;
            auto ent = LoadProxyEntity(entry.filePath());
            // Corrupted profile?
            if (ent == nullptr || ent->bean == nullptr || !groups.contains(ent->gid)) {
                DeleteProfile(id);
                continue;
            }
            profiles[id] = ent;
        }
        // First setup
        if (groups.empty()) {
            auto defaultGroup = NekoGui::ProfileManager::NewGroup();
            defaultGroup->name = QObject::tr("Default");
            profileManager->AddGroup(defaultGroup);
        }
        //
        if (dataStore->flag_reorder) {
            {
                // remove all (contains orphan)
                for (const auto &profile: profiles) {
                    QFile::remove(profile.second->fn);
                }
            }
            std::map<int, int> gidOld2New;
            {
                int i = 0;
                int ii = 0;
                std::map<int, std::shared_ptr<ProxyEntity>> newProfiles;
                for (auto gid: groupsTabOrder) {
                    auto group = GetGroup(gid);
                    const auto newGid = ii++;
                    gidOld2New[gid] = newGid;
                    for (auto const &profile: ProfilesWithOrder(group)) {
                        auto newId = i++;
                        profile->id = newId;
                        profile->gid = newGid;
                        profile->fn = QString("profiles/%1.json").arg(newId);
                        profile->Save();
                        newProfiles[newId] = profile;
                    }
                    group->order = {};
                    group->Save();
                }
                profiles = newProfiles;
            }
            {
                QList<int> newGroupsIdOrder;
                std::map<int, std::shared_ptr<Group>> newGroups;
                for (auto oldGid: groupsTabOrder) {
                    auto newId = gidOld2New[oldGid];
                    auto group = groups[oldGid];
                    QFile::remove(group->fn);
                    group->id = newId;
                    group->fn = QString("groups/%1.json").arg(newId);
                    group->Save();
                    newGroups[newId] = group;
                    newGroupsIdOrder << newId;
                }
                groups = newGroups;
                groupsTabOrder = newGroupsIdOrder;
            }
            QMessageBox::information(nullptr, software_name, tr("Profiles and groups reordered."));
        }
    }

    void ProfileManager::SaveManager() {
        JsonStore::Save();
    }

    std::shared_ptr<ProxyEntity> ProfileManager::LoadProxyEntity(const QString &jsonPath) {
        // Load type
        QFile file(jsonPath);
        if (!file.open(QIODevice::ReadOnly)) return nullptr;
        QByteArray data = file.readAll();
        QJsonParseError err;
        QJsonObject obj = QJsonDocument::fromJson(data, &err).object();
        if (err.error != QJsonParseError::NoError) return nullptr;
        QString type = obj.value("type").toString();

        // Load content
        auto ent = NewProxyEntity(type);
        if (ent->bean) {
            ent->load_control_must = true;
            ent->fn = jsonPath;
            ent->last_save_hash = qHash(data);
            ent->FromJson(obj);
        }

        return ent;
    }

    //  新建的不给 fn 和 id

    std::shared_ptr<ProxyEntity> ProfileManager::NewProxyEntity(const QString &type) {
        if (type == "socks" || type == "socks4" || type == "socks4a" || type == "socks5" || type == "socks5h") {
            return std::make_shared<ProxyEntity>(
                "socks",
                new NekoGui_fmt::SocksHttpBean(NekoGui_fmt::SocksHttpBean::type_Socks5));
        } else if (type == "http" || type == "https") {
            return std::make_shared<ProxyEntity>(
                "http",
                new NekoGui_fmt::SocksHttpBean(NekoGui_fmt::SocksHttpBean::type_HTTP));
        } else if (type == "shadowsocks" || type == "ss") {
            return std::make_shared<ProxyEntity>(
                "shadowsocks",
                new NekoGui_fmt::ShadowSocksBean);
        } else if (type == "shadowsocksr" || type == "ssr") {
            return std::make_shared<ProxyEntity>(
                "shadowsocksr",
                new NekoGui_fmt::ShadowSocksRBean);
        } else if (type == "vmess") {
            return std::make_shared<ProxyEntity>(
                "vmess",
                new NekoGui_fmt::VMessBean);
        } else if (type == "trojan") {
            return std::make_shared<ProxyEntity>(
                "trojan",
                new NekoGui_fmt::TrojanVLESSBean(NekoGui_fmt::TrojanVLESSBean::proxy_Trojan));
        } else if (type == "vless") {
            return std::make_shared<ProxyEntity>(
                "vless",
                new NekoGui_fmt::TrojanVLESSBean(NekoGui_fmt::TrojanVLESSBean::proxy_VLESS));
        } else if (type == "naive" || type == "naive+https" || type == "naive+quic") {
            return std::make_shared<ProxyEntity>(
                "naive",
                new NekoGui_fmt::NaiveBean);
        } else if (type == "hysteria" || type == "hy") {
            return std::make_shared<ProxyEntity>(
                "hysteria",
                new NekoGui_fmt::QUICBean(NekoGui_fmt::QUICBean::proxy_Hysteria));
        } else if (type == "hysteria2" || type == "hy2") {
            return std::make_shared<ProxyEntity>(
                "hysteria2",
                new NekoGui_fmt::QUICBean(NekoGui_fmt::QUICBean::proxy_Hysteria2));
        } else if (type == "tuic") {
            return std::make_shared<ProxyEntity>(
                "tuic",
                new NekoGui_fmt::QUICBean(NekoGui_fmt::QUICBean::proxy_TUIC));
        } else if (type == "anytls") {
            return std::make_shared<ProxyEntity>(
                "anytls",
                new NekoGui_fmt::AnyTLSBean);
        } else if (type == "ssh") {
            return std::make_shared<ProxyEntity>(
                "ssh",
                new NekoGui_fmt::SSHBean);
        } else if (type == "wireguard" || type == "wg") {
            return std::make_shared<ProxyEntity>(
                "wireguard",
                new NekoGui_fmt::WireGuardBean);
        } else if (type == "custom") {
            return std::make_shared<ProxyEntity>(
                "custom",
                new NekoGui_fmt::CustomBean(false));
        } else if (type == "extra") {
            return std::make_shared<ProxyEntity>(
                "extra",
                new NekoGui_fmt::CustomBean(true));
        } else if (type == "chain") {
            return std::make_shared<ProxyEntity>(
                "chain",
                new NekoGui_fmt::ChainBean);
        }

        return std::make_shared<ProxyEntity>(type, nullptr);
    }

    std::shared_ptr<Group> ProfileManager::NewGroup() {
        return std::make_shared<Group>();
    }

    // Profile

    int ProfileManager::NewProfileID() const {
        return profiles.empty() ? 0 : profiles.rbegin()->first + 1;
    }

    bool ProfileManager::AddProfile(const std::shared_ptr<ProxyEntity> &ent, int gid) {
        if (ent->id >= 0) {
            return false;
        }

        ent->gid = gid < 0 ? dataStore->current_group : gid;
        ent->id = NewProfileID();
        profiles[ent->id] = ent;

        ent->fn = QString("profiles/%1.json").arg(ent->id);
        ent->Save();
        return true;
    }

    void ProfileManager::DeleteProfile(int id) {
        if (id < 0) return;
        if (dataStore->started_id == id) return;
        profiles.erase(id);
        QFile(QString("profiles/%1.json").arg(id)).remove();
    }

    void ProfileManager::MoveProfile(const std::shared_ptr<ProxyEntity> &ent, int gid) {
        if (gid == ent->gid || gid < 0) return;
        auto oldGroup = GetGroup(ent->gid);
        if (oldGroup != nullptr && !oldGroup->order.isEmpty()) {
            oldGroup->order.removeAll(ent->id);
            oldGroup->Save();
        }
        auto newGroup = GetGroup(gid);
        if (newGroup != nullptr && !newGroup->order.isEmpty()) {
            newGroup->order.push_back(ent->id);
            newGroup->Save();
        }
        ent->gid = gid;
        ent->Save();
    }

    std::shared_ptr<ProxyEntity> ProfileManager::GetProfile(int id) {
        auto it = profiles.find(id);
        return it != profiles.end() ? it->second : nullptr;
    }

    QList<std::shared_ptr<ProxyEntity>> ProfileManager::Profiles(int gid) {
        QList<std::shared_ptr<ProxyEntity>> ret;
        for (const auto &[_, profile]: profiles) {
            if (gid == profile->gid) ret += profile;
        }
        return ret;
    }

    QList<std::shared_ptr<ProxyEntity>> ProfileManager::ProfilesWithOrder(const std::shared_ptr<Group> &group) {
        if (group == nullptr) return {};

        // 修复 group->order:剔除孤儿 id,补全漏加的节点
        bool changed = group->order.removeIf([this](int id) { return !profiles.contains(id); });
        for (const auto &[pid, profile]: profiles) {
            if (profile->gid == group->id && !group->order.contains(pid)) {
                group->order.append(pid);
                changed = true;
            }
        }
        if (changed) group->Save();

        QList<std::shared_ptr<ProxyEntity>> ret;
        if (group->order.isEmpty()) {
            ret = Profiles(group->id);
        } else {
            for (auto _id: group->order) {
                if (auto ent = GetProfile(_id)) ret += ent;
            }
        }
        return ret;
    }

    // Group

    std::shared_ptr<Group> ProfileManager::LoadGroup(const QString &jsonPath) {
        auto ent = std::make_shared<Group>();
        ent->fn = jsonPath;
        return ent->Load() ? ent : nullptr;
    }

    int ProfileManager::NewGroupID() const {
        return groups.empty() ? 0 : groups.rbegin()->first + 1;
    }

    bool ProfileManager::AddGroup(const std::shared_ptr<Group> &ent) {
        if (ent->id >= 0) {
            return false;
        }

        ent->id = NewGroupID();
        groups[ent->id] = ent;
        groupsTabOrder.push_back(ent->id);

        ent->fn = QString("groups/%1.json").arg(ent->id);
        ent->Save();
        return true;
    }

    void ProfileManager::DeleteGroup(int gid) {
        if (groups.size() <= 1) return;
        QList<int> toDelete;
        for (const auto &[id, profile]: profiles) {
            if (profile->gid == gid) toDelete += id; // map访问中，不能操作
        }
        for (const auto &id: toDelete) {
            DeleteProfile(id);
        }
        groups.erase(gid);
        groupsTabOrder.removeAll(gid);
        QFile(QString("groups/%1.json").arg(gid)).remove();
    }

    std::shared_ptr<Group> ProfileManager::GetGroup(int id) {
        auto it = groups.find(id);
        return it != groups.end() ? it->second : nullptr;
    }

    std::shared_ptr<Group> ProfileManager::CurrentGroup() {
        return GetGroup(dataStore->current_group);
    }

} // namespace NekoGui