#pragma once

#include <QWidget>
#include "ui/edit/ProfileEditor.hpp"

namespace NekoGui_fmt {
    class NaiveBean;
}

QT_BEGIN_NAMESPACE
namespace Ui {
    class EditNaive;
}
QT_END_NAMESPACE

class EditNaive : public QWidget, public ProfileEditor {
    Q_OBJECT

public:
    explicit EditNaive(QWidget *parent = nullptr);

    ~EditNaive() override;

    void onStart(const std::shared_ptr<NekoGui::ProxyEntity> &_ent) override;

    bool onEnd() override;

private:
    Ui::EditNaive *ui;
    NekoGui_fmt::NaiveBean *bean = nullptr;

    struct {
        QString certificate;
        QString extra_headers;
    } CACHE;

    void update_cache_buttons();

private slots:

    void on_certificate_clicked();

    void on_extra_headers_clicked();
};
