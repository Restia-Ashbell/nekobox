#include "ui/edit/EditNaive.hpp"
#include "ui_EditNaive.h"

#include "common/GuiUtils.hpp"
#include "protocol/NaiveBean.hpp"

#include <QInputDialog>

EditNaive::EditNaive(QWidget *parent) : QWidget(parent), ui(new Ui::EditNaive) {
    ui->setupUi(this);
}

EditNaive::~EditNaive() {
    delete ui;
}

void EditNaive::onStart(std::shared_ptr<NekoGui::ProxyEntity> _ent) {
    this->ent = _ent;
    auto bean = this->ent->Bean<NekoGui_fmt::NaiveBean>();

    P_LOAD_STRING(username);
    P_LOAD_STRING(password);
    P_LOAD_COMBO_STRING(protocol);
    P_C_LOAD_STRING(extra_headers);
    P_LOAD_STRING(sni);
    P_C_LOAD_STRING(certificate);
    P_LOAD_INT(insecure_concurrency);

    update_cache_buttons();
}

bool EditNaive::onEnd() {
    auto bean = this->ent->Bean<NekoGui_fmt::NaiveBean>();

    P_SAVE_STRING(username);
    P_SAVE_STRING(password);
    P_SAVE_COMBO_STRING(protocol);
    bean->sni = ui->sni->text().trimmed();
    bean->extra_headers = CACHE.extra_headers.trimmed();
    bean->certificate = CACHE.certificate.trimmed();
    P_SAVE_INT(insecure_concurrency);

    return true;
}

void EditNaive::update_cache_buttons() {
    ui->certificate->setText(CACHE.certificate.isEmpty() ? tr("Not set") : tr("Already set"));
    ui->extra_headers->setText(CACHE.extra_headers.isEmpty() ? tr("Not set") : tr("Already set"));
}

void EditNaive::on_certificate_clicked() {
    bool ok;
    auto txt = QInputDialog::getMultiLineText(this, tr("Certificate"), "", CACHE.certificate, &ok);
    if (ok) {
        CACHE.certificate = txt;
        update_cache_buttons();
    }
}

void EditNaive::on_extra_headers_clicked() {
    bool ok;
    auto txt = QInputDialog::getMultiLineText(this, tr("Extra headers"), "", CACHE.extra_headers, &ok);
    if (ok) {
        CACHE.extra_headers = txt;
        update_cache_buttons();
    }
}
