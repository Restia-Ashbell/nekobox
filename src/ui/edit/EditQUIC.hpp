#pragma once

#include <QWidget>

#include "ui/edit/ProfileEditor.hpp"

QT_BEGIN_NAMESPACE
namespace Ui {
    class EditQUIC;
}
QT_END_NAMESPACE

class EditQUIC : public QWidget, public ProfileEditor {
    Q_OBJECT

public:
    explicit EditQUIC(QWidget *parent = nullptr);

    ~EditQUIC() override;

    void onStart(std::shared_ptr<NekoGui::ProxyEntity> _ent) override;

    bool onEnd() override;

private:
    Ui::EditQUIC *ui;
    std::shared_ptr<NekoGui::ProxyEntity> ent;

    struct {
        QString caText;
    } CACHE;

    void update_cache_buttons();

private slots:

    void on_certificate_clicked();
};
