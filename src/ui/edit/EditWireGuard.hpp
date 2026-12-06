#pragma once

#include <QWidget>
#include "ui/edit/ProfileEditor.hpp"

namespace NekoGui_fmt {
    class WireGuardBean;
}

QT_BEGIN_NAMESPACE
namespace Ui {
    class EditWireGuard;
}
QT_END_NAMESPACE

class EditWireGuard : public QWidget, public ProfileEditor {
    Q_OBJECT

public:
    explicit EditWireGuard(QWidget *parent = nullptr);

    ~EditWireGuard() override;

    void onStart(const std::shared_ptr<NekoGui::ProxyEntity> &_ent) override;

    bool onEnd() override;

private:
    Ui::EditWireGuard *ui;
    NekoGui_fmt::WireGuardBean *bean = nullptr;
};
