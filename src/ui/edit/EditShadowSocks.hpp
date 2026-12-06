#pragma once

#include <QWidget>
#include "ui/edit/ProfileEditor.hpp"

namespace NekoGui_fmt {
    class ShadowSocksBean;
}

namespace Ui {
    class EditShadowSocks;
}

class EditShadowSocks : public QWidget, public ProfileEditor {
    Q_OBJECT

public:
    explicit EditShadowSocks(QWidget *parent = nullptr);

    ~EditShadowSocks() override;

    void onStart(const std::shared_ptr<NekoGui::ProxyEntity> &_ent) override;

    bool onEnd() override;

private:
    Ui::EditShadowSocks *ui;
    NekoGui_fmt::ShadowSocksBean *bean = nullptr;
};
