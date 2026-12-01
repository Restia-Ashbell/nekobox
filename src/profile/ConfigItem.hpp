#pragma once

#include <QJsonObject>
#include <QObject>

#include "common/Utils.hpp"

namespace NekoGui_ConfigItem {
    // 子类通过 Q_PROPERTY(<Type> <jsonKey> MEMBER <member>|<READ> ...) 声明可序列化字段
    // JsonStore 通过 QMetaObject 反射遍历属性完成 (反) 序列化,支持嵌套 JsonStore 递归
    class JsonStore : public QObject {
        Q_OBJECT
    public:
        QString fn;
        bool load_control_must = false; // must load from file
        bool save_control_no_save = false;
        size_t last_save_hash = 0;

        explicit JsonStore(QObject *parent = nullptr) : QObject(parent) {}

        QJsonObject ToJson();

        void FromJson(const QJsonObject &json);

        bool Save();

        bool Load();
    };
} // namespace NekoGui_ConfigItem

using namespace NekoGui_ConfigItem;
