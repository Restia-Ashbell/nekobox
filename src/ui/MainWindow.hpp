#pragma once

#include <QCheckBox>
#include <QFuture>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMutex>
#include <QProcess>
#include <QSystemTrayIcon>
#include <QTextCursor>

#include "profile/ProxyEntity.hpp"
#include "ui/table/ProfileTableView.hpp"

QT_BEGIN_NAMESPACE
namespace Ui {
    class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    ~MainWindow() override;

    static MainWindow *instance();

    void refresh_proxy(int id);

    void refresh_group(int gid = -1);

    void refresh_groups();

    void refresh_status();

    void neko_start(int _id = -1);

    void neko_stop(bool wait = false);

    void neko_set_spmode_vpn(bool enable);

    void neko_set_spmode_system_proxy(bool enable);

    void cleanup_on_exit();

    bool get_elevated_permissions();

    void show_log_impl(const QString &log);

    void start_select_mode(QObject *context, const std::function<void(int)> &callback);

    void RegisterHotkey(bool unregister);

signals:

    void profile_selected(int id);

    void groupUpdated(int gid);

public slots:

    void on_commitDataRequest();

    void on_menu_exit_triggered();

private slots:

    void on_menu_manage_groups_triggered();

    void on_menu_basic_settings_triggered();

    void on_menu_routing_settings_triggered();

    void on_menu_hotkey_settings_triggered();

    void on_menu_documentation_triggered();

    void on_menu_source_code_triggered();

    void on_menu_check_update_triggered();

    void on_menu_add_from_input_triggered();

    void on_menu_add_from_clipboard_triggered();

    void on_menu_clone_triggered();

    void on_menu_move_triggered();

    void on_menu_delete_triggered();

    void on_menu_reset_traffic_triggered();

    void on_menu_profile_debug_info_triggered();

    void on_menu_copy_links_triggered();

    void on_menu_copy_links_nkr_triggered();

    void on_menu_export_config_triggered();

    void on_menu_scan_qr_triggered();

    void on_menu_clear_test_result_triggered();

    void on_menu_select_all_triggered();

    void on_menu_delete_repeat_triggered();

    void on_menu_remove_unavailable_triggered();

    void on_menu_update_subscription_triggered();

    void on_menu_resolve_domain_triggered();

    void on_masterLogBrowser_customContextMenuRequested(const QPoint &pos);

    void on_tabWidget_currentChanged(int index);

    void onTabBarContextMenuRequested(const QPoint &pos);

private:
    enum TestMode {
        TcpPing,
        HttpLatency,
        DnsLatency,
        DownloadSpeed,
        IpLookup
    };

    void refreshLogSearchSelection(bool moveCursor);

    void findLogMatch(bool forward);

    void importFromText(const QString &raw);

    QList<std::shared_ptr<NekoGui::ProxyEntity>> get_now_selected_list();

    void dialog_message_impl(const QString &sender, const QString &info);

    void applyDataStoreSettings();

    QIcon getIcon(bool isTray = false);

    ProfileTableView *findTableView(int gid) const;

    ProfileTableView *createProfileTable(int gid);

    template<typename DialogType, typename... Args>
    void openDialog(Args &&...args);

    void display_qr_link(bool nkrFormat = false);

    void test_selected_profiles(TestMode mode, const QString &target, int timeout);

    void test_running_profile();

    void CheckUpdate();

    Ui::MainWindow *ui;
    QLabel *status_dot;
    QLabel *status_state;
    QLabel *status_speed;
    QCheckBox *checkBox_TUN;
    QCheckBox *checkBox_SystemProxy;
    QLineEdit *search;
    QSystemTrayIcon *tray;
    //
    bool qvLogAutoScoll = true;
    int logSearchIndex = -1;
    QList<QTextCursor> logSearchMatches;
    //
    std::shared_ptr<NekoGui::ProxyEntity> running;
    QList<std::shared_ptr<QProcess>> running_ext;
    //
    bool select_mode = false;
    QMutex mu_state;
    int exit_reason = 0;
    //
    QList<std::shared_ptr<NekoGui::ProxyEntity>> testProfiles;
    QFuture<void> testFuture;

protected:
    void closeEvent(QCloseEvent *event) override;

    bool eventFilter(QObject *obj, QEvent *event) override;
};
