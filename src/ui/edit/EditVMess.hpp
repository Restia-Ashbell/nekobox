#pragma once

#include <QWidget>
#include "ui/edit/ProfileEditor.hpp"

namespace NekoGui_fmt {
    class VMessBean;
}

QT_BEGIN_NAMESPACE
namespace Ui {
    class EditVMess;
}
QT_END_NAMESPACE

class EditVMess : public QWidget, public ProfileEditor {
    Q_OBJECT

public:
    explicit EditVMess(QWidget *parent = nullptr);

    ~EditVMess() override;

    void onStart(const std::shared_ptr<NekoGui::ProxyEntity> &_ent) override;

    bool onEnd() override;

private:
    Ui::EditVMess *ui;
    NekoGui_fmt::VMessBean *bean = nullptr;
};
