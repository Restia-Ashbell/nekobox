#pragma once

#include "protocol/AbstractBean.hpp"

namespace NekoGui_fmt {
    class CustomBean : public AbstractBean {
        Q_OBJECT
        Q_PROPERTY(QString core MEMBER core)
        Q_PROPERTY(QStringList cmd MEMBER command)
        Q_PROPERTY(QString cs MEMBER config_simple)
        Q_PROPERTY(QString cs_suffix MEMBER config_suffix)

    public:
        QString core;
        QList<QString> command;
        QString config_suffix;
        QString config_simple;

        CustomBean(bool external) : AbstractBean(0) { this->external = external; }

        QString DisplayType() override {
            if (external) return !core.isEmpty() ? core : "Extra";
            auto obj = QString2QJsonObject(config_simple);
            return obj.contains("type") ? obj["type"].toString() : "Custom";
        }

        QString DisplayCoreType() override {
            return external ? core : software_core_name;
        }

        QString DisplayAddress() override {
            if (external) return AbstractBean::DisplayAddress();
            auto obj = QString2QJsonObject(config_simple);
            if (obj.contains("server") && obj.contains("server_port")) {
                return MakeHostPort(obj["server"].toString(), obj["server_port"].toInt());
            } else {
                return {};
            }
        }

        ExternalBuildResult BuildExternal(int mapping_port, int socks_port) override;

        QJsonObject BuildCoreObjSingBox() override;
    };
} // namespace NekoGui_fmt