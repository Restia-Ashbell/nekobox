#pragma once

#include <QWidget>
#include "ui/edit/ProfileEditor.hpp"

namespace NekoGui_fmt {
    class TrojanVLESSBean;
}

QT_BEGIN_NAMESPACE
namespace Ui {
    class EditTrojanVLESS;
}
QT_END_NAMESPACE

class EditTrojanVLESS : public QWidget, public ProfileEditor {
    Q_OBJECT

public:
    explicit EditTrojanVLESS(QWidget *parent = nullptr);

    ~EditTrojanVLESS() override;

    void onStart(const std::shared_ptr<NekoGui::ProxyEntity> &_ent) override;

    bool onEnd() override;

private:
    Ui::EditTrojanVLESS *ui;
    NekoGui_fmt::TrojanVLESSBean *bean = nullptr;
};
