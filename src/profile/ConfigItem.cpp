#include "profile/ConfigItem.hpp"

#include <QMessageBox>
#include <QMetaProperty>
#include <QSaveFile>

namespace NekoGui_ConfigItem {

    QJsonObject JsonStore::ToJson() {
        QJsonObject json;
        const auto *mo = metaObject();
        for (int i = 0; i < mo->propertyCount(); ++i) {
            const auto property = mo->property(i);
            if (property.enclosingMetaObject() == &QObject::staticMetaObject) continue;

            const auto value = property.read(this);
            const auto type = property.metaType();
            const QLatin1StringView key(property.name());

            if (type == QMetaType::fromType<QString>() && value.toString().isEmpty()) continue;

            // QJsonValue::fromVariant() does not support QList<int>.
            if (type == QMetaType::fromType<QList<int>>()) {
                json.insert(key, QList2QJsonArray(value.value<QList<int>>()));
                continue;
            }

            if (auto *store = value.value<JsonStore *>()) {
                json.insert(key, store->ToJson());
                continue;
            }

            json.insert(key, QJsonValue::fromVariant(value));
        }
        return json;
    }

    void JsonStore::FromJson(const QJsonObject &json) {
        const auto *mo = metaObject();
        for (int i = 0; i < mo->propertyCount(); ++i) {
            const auto property = mo->property(i);
            if (property.enclosingMetaObject() == &QObject::staticMetaObject) continue;

            const auto it = json.constFind(QLatin1StringView(property.name()));
            if (it == json.constEnd()) continue;

            const QJsonValue value = *it;
            const auto type = property.metaType();

            // QVariantList cannot be converted to QList<int>.
            if (type == QMetaType::fromType<QList<int>>()) {
                if (value.isArray()) {
                    property.write(this, QVariant::fromValue(QJsonArray2QList<int>(value.toArray())));
                }
                continue;
            }

            if (auto *store = property.read(this).value<JsonStore *>()) {
                if (value.isObject()) {
                    store->FromJson(value.toObject());
                }
                continue;
            }

            property.write(this, value.toVariant());
        }
    }

    bool JsonStore::Save() {
        if (save_control_no_save) return false;

        const auto content = QJsonDocument(ToJson()).toJson();
        const auto hash = qHash(content);
        const bool changed = last_save_hash != hash;
        if (!changed && QFile::exists(fn)) {
            return false;
        }

        QSaveFile file(fn);
        if (!file.open(QIODevice::WriteOnly) || file.write(content) != content.size() || !file.commit()) {
            QMessageBox::warning(nullptr, tr("Error"), tr("Failed to write config file %1:\n%2").arg(fn, file.errorString()));
            return false;
        }
        last_save_hash = hash;

        return changed;
    }

    bool JsonStore::Load() {
        QFile file(fn);
        if (!file.open(QIODevice::ReadOnly)) {
            if (load_control_must || file.exists()) {
                QMessageBox::warning(nullptr, tr("Error"), tr("Failed to open config file %1:\n%2").arg(fn, file.errorString()));
            }
            return false;
        }

        const auto data = file.readAll();
        last_save_hash = qHash(data);
        const auto doc = QJsonDocument::fromJson(data);
        if (doc.isObject()) {
            FromJson(doc.object());
        }

        return true;
    }

} // namespace NekoGui_ConfigItem
