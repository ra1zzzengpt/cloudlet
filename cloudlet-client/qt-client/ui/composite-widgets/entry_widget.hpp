//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_ENTRY_WIDGET_HPP
#define CLOUDLET_ENTRY_WIDGET_HPP
#include <QCheckBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>
#include <QWidget>

#include <cloudlet-client/core/gateways/i_configuration_gateway.hpp>
#include <cloudlet-client/core/usecases/login.hpp>
#include <cloudlet-client/core/usecases/register.hpp>
#include <cloudlet-client/core/domain/file_info.hpp>


class EntryWidget : public QWidget
{
    Q_OBJECT
public:
    explicit EntryWidget(LoginUC& login_uc, RegisterUC& register_uc, QWidget* parent);
signals:
    void login(std::uint32_t id, std::string login, /*std::uint32_t capacity,*/ bool admin, std::uintmax_t size, std::uintmax_t used_size, std::vector<FileInfo> file_infos);
private:
    QVBoxLayout* m_root_layout;

    // MAIN GROUPBOX
    QGroupBox* m_main_groupbox;
    QVBoxLayout* m_main_layout;

    // RADIOBUTTONS
    QHBoxLayout* m_radio_button_layout;
    QRadioButton* m_login_radio_button;
    QRadioButton* m_register_radio_button;

    // LOGIN
    QVBoxLayout* m_login_layout;
    QLabel* m_login_label;
    QHBoxLayout* m_login_name_layout;
    QLabel* m_login_name_label;
    QLineEdit* m_login_name_line_edit;
    QHBoxLayout* m_login_password_layout;
    QLabel* m_login_password_label;
    QLineEdit* m_login_password_line_edit;

    void on_login(Package package);

    // REGISTER
    QVBoxLayout* m_register_layout;
    QLabel* m_register_label;
    QHBoxLayout* m_register_name_layout;
    QLabel* m_register_login_name_label;
    QLineEdit* m_register_login_name_line_edit;
    QHBoxLayout* m_register_password_layout;
    QLabel* m_register_password_label;
    QLineEdit* m_register_password_line_edit;
    QHBoxLayout* m_register_password_check_layout;
    QLabel* m_register_password_checker_label;
    QLineEdit* m_register_password_checker_line_edit;

    void on_register(Package package);

    // CHECKBOXES
    QCheckBox* m_remember_me_checkbox;

    // LOWER BUTTONS
    QPushButton* m_login_button;
    QPushButton* m_register_button;

    LoginUC& login_uc_;
    RegisterUC& register_uc_;
};


#endif //CLOUDLET_ENTRY_WIDGET_HPP
