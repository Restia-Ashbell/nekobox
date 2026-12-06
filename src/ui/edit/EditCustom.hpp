#pragma once

#include <QWidget>
#include "ui/edit/ProfileEditor.hpp"

namespace NekoGui_fmt {
    class CustomBean;
}

QT_BEGIN_NAMESPACE
namespace Ui {
    class EditCustom;
}
QT_END_NAMESPACE

class EditCustom : public QWidget, public ProfileEditor {
    Q_OBJECT

public:
    explicit EditCustom(QWidget *parent = nullptr);

    ~EditCustom() override;

    void onStart(const std::shared_ptr<NekoGui::ProxyEntity> &_ent) override;

    bool onEnd() override;

private:
    Ui::EditCustom *ui;
    NekoGui_fmt::CustomBean *bean = nullptr;

private slots:

    void on_as_json_clicked();
};
