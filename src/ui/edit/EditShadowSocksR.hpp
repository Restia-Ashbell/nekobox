#pragma once

#include <QWidget>
#include "ui/edit/ProfileEditor.hpp"

namespace NekoGui_fmt {
    class ShadowSocksRBean;
}

QT_BEGIN_NAMESPACE
namespace Ui {
    class EditShadowSocksR;
}
QT_END_NAMESPACE

class EditShadowSocksR : public QWidget, public ProfileEditor {
    Q_OBJECT

public:
    explicit EditShadowSocksR(QWidget *parent = nullptr);

    ~EditShadowSocksR() override;

    void onStart(const std::shared_ptr<NekoGui::ProxyEntity> &_ent) override;

    bool onEnd() override;

private:
    Ui::EditShadowSocksR *ui;
    NekoGui_fmt::ShadowSocksRBean *bean = nullptr;
};