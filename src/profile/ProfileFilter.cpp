#include "ProfileFilter.hpp"

namespace NekoGui {

    QString ProfileFilter::Key(const std::shared_ptr<ProxyEntity> &ent, bool by_address) {
        return by_address && ent->type != "custom" && ent->type != "extra"
                   ? ent->bean->DisplayAddress() + ent->bean->DisplayType()
                   : QJsonObject2QString(ent->bean->ToJson(), true) + ent->bean->DisplayType();
    }

    QList<std::shared_ptr<ProxyEntity>> ProfileFilter::Dup(const QList<std::shared_ptr<ProxyEntity>> &list) {
        QList<std::shared_ptr<ProxyEntity>> result;
        QSet<QString> seen;

        for (const auto &ent: list) {
            const auto key = Key(ent, true);
            if (seen.contains(key)) {
                result.append(ent);
            } else {
                seen.insert(key);
            }
        }

        return result;
    }

    std::tuple<QList<std::shared_ptr<ProxyEntity>>, QList<std::shared_ptr<ProxyEntity>>,
               QList<std::shared_ptr<ProxyEntity>>, QList<std::shared_ptr<ProxyEntity>>>
    ProfileFilter::Diff(const QList<std::shared_ptr<ProxyEntity>> &list1, const QList<std::shared_ptr<ProxyEntity>> &list2) {
        QList<std::shared_ptr<ProxyEntity>> common1, common2, only1, only2;
        QHash<QString, std::shared_ptr<ProxyEntity>> map1, map2;
        QList<QString> keys1;
        keys1.reserve(list1.size());

        for (const auto &ent: list1) {
            const auto key = Key(ent, false);
            keys1.append(key);
            map1.insert(key, ent);
        }

        for (const auto &ent: list2) {
            const auto key = Key(ent, false);
            map2.insert(key, ent);
            const auto it = map1.constFind(key);
            if (it != map1.constEnd()) {
                common1.append(*it);
                common2.append(ent);
            } else {
                only2.append(ent);
            }
        }

        for (int i = 0; i < keys1.size(); ++i) {
            if (!map2.contains(keys1[i]))
                only1.append(list1[i]);
        }

        return {common1, common2, only1, only2};
    }

} // namespace NekoGui