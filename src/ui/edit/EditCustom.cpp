#include "ui/edit/EditCustom.hpp"
#include "ui_EditCustom.h"

#include <QMessageBox>

#include "common/Utils.hpp"
#include "profile/DataStore.hpp"
#include "protocol/CustomBean.hpp"
#include "ui/JsonEditor.hpp"

EditCustom::EditCustom(QWidget *parent) : QWidget(parent), ui(new Ui::EditCustom) {
    ui->setupUi(this);
}

EditCustom::~EditCustom() {
    delete ui;
}

void EditCustom::onStart(const std::shared_ptr<NekoGui::ProxyEntity> &_ent) {
    bean = _ent->Bean<NekoGui_fmt::CustomBean>();

    ui->config_simple->setPlainText(bean->config_simple);

    if (bean->external) {
        for (const auto &[key, value]: NekoGui::dataStore->extra_core.asKeyValueRange()) {
            if (!value.toString().isEmpty()) ui->core->addItem(key);
        }

        ui->core->setCurrentText(bean->core);
        ui->command->setText(bean->command.join(" "));
        ui->config_suffix->setCurrentText(bean->config_suffix);

        ui->config_simple->setPlaceholderText(
            "example:\n"
            "  server-address: \"%server_addr%:%server_port%\"\n"
            "  listen-address: \"127.0.0.1\"\n"
            "  listen-port: %socks_port%\n"
            "  host: your-domain.com\n"
            "  sni: your-domain.com\n");
    } else {
        ui->core->hide();
        ui->core_l->setText(tr("Please fill the outbound or complete config."));
        ui->w_ext1->hide();
        ui->w_ext2->hide();
    }
}

bool EditCustom::onEnd() {
    if (bean->external) {
        if (ui->core->currentText().isEmpty()) {
            QMessageBox::warning(this, software_name, tr("Please select a core."));
            return false;
        }

        bean->core = ui->core->currentText();
        bean->command = ui->command->text().split(" ", Qt::SkipEmptyParts);
        bean->config_suffix = ui->config_suffix->currentText();
    }

    bean->config_simple = ui->config_simple->toPlainText().trimmed();

    return true;
}

void EditCustom::on_as_json_clicked() {
    JsonEditor editor(ui->config_simple->toPlainText(), this);
    const auto doc = editor.OpenEditor();
    if (doc) ui->config_simple->setPlainText(doc->toJson(QJsonDocument::Indented));
}
