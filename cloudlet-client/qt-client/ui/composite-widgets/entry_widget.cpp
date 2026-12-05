#include <cloudlet-client/qt-client/ui/composite-widgets/entry_widget.hpp>

#include <iostream>
#include <QVBoxLayout>
#include <QLabel>
#include <QRadioButton>
#include <QGroupBox>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QCheckBox>
#include <nlohmann/json.hpp>

#include <cloudlet-client/core/parsers/response_parser.hpp>
#include <cloudlet-protocol/utils/bytes_cast.hpp>

EntryWidget::EntryWidget(LoginUC& login_uc, RegisterUC& register_uc, QWidget *parent) :
QWidget(parent),
login_uc_(login_uc),
register_uc_(register_uc)
{
    m_root_layout = new QVBoxLayout(this);

    // ===================== MAIN GROUPBOX ==========================
    m_main_groupbox = new QGroupBox("Authorization", this);
    m_main_groupbox->setAlignment(Qt::AlignCenter);

    m_main_layout = new QVBoxLayout(m_main_groupbox);

    // ====================== RADIOBUTTONS ==========================
    m_radio_button_layout = new QHBoxLayout();

    m_login_radio_button = new QRadioButton("Login", this);
    m_login_radio_button->setChecked(true);
    m_register_radio_button = new QRadioButton("Register", this);

    m_radio_button_layout->addWidget(m_login_radio_button);
    m_radio_button_layout->addStretch();
    m_radio_button_layout->addWidget(m_register_radio_button);

    // ========================= LOGIN LAYOUT =============================

    m_login_layout = new QVBoxLayout();

    m_login_label = new QLabel("Login", this);

    m_login_name_layout = new QHBoxLayout();

    m_login_name_label = new QLabel("Login:", this);
    m_login_name_line_edit = new QLineEdit(this);
    m_login_name_line_edit->setPlaceholderText("Your cloudlet account login...");

    m_login_name_layout->addWidget(m_login_name_label);
    m_login_name_layout->addWidget(m_login_name_line_edit);

    m_login_password_layout = new QHBoxLayout();

    m_login_password_label = new QLabel("Password:", this);
    m_login_password_line_edit = new QLineEdit(this);
    m_login_password_line_edit->setPlaceholderText("Your cloudlet account password...");
    m_login_password_line_edit->setEchoMode(QLineEdit::Password);

    m_login_password_layout->addWidget(m_login_password_label);
    m_login_password_layout->addWidget(m_login_password_line_edit);

    m_login_layout->addWidget(m_login_label);
    m_login_layout->addLayout(m_login_name_layout);
    m_login_layout->addLayout(m_login_password_layout);

    // ========================== REGISTER LAYOUT ============================

    m_register_layout = new QVBoxLayout();

    m_register_label = new QLabel("Registration", this);
    m_register_label->setVisible(false);

    m_register_name_layout = new QHBoxLayout();

    m_register_login_name_label = new QLabel("Login:", this);
    m_register_login_name_label->setVisible(false);
    m_register_login_name_line_edit = new QLineEdit(this);
    m_register_login_name_line_edit->setPlaceholderText("Your cloudlet account login...");
    m_register_login_name_line_edit->setVisible(false);

    m_register_name_layout->addWidget(m_register_login_name_label);
    m_register_name_layout->addWidget(m_register_login_name_line_edit);

    m_register_password_layout = new QHBoxLayout();

    m_register_password_label = new QLabel("Password:", this);
    m_register_password_label->setVisible(false);
    m_register_password_line_edit = new QLineEdit(this);
    m_register_password_line_edit->setPlaceholderText("Your cloudlet account password...");
    m_register_password_line_edit->setVisible(false);
    m_register_password_line_edit->setEchoMode(QLineEdit::Password);

    m_register_password_layout->addWidget(m_register_password_label);
    m_register_password_layout->addWidget(m_register_password_line_edit);

    m_register_password_check_layout = new QHBoxLayout();

    m_register_password_checker_label = new QLabel("Repeat password:", this);
    m_register_password_checker_label->setVisible(false);
    m_register_password_checker_line_edit = new QLineEdit(this);
    m_register_password_checker_line_edit->setPlaceholderText("Repeat your cloudlet account password...");
    m_register_password_checker_line_edit->setVisible(false);
    m_register_password_checker_line_edit->setEchoMode(QLineEdit::Password);

    m_register_password_check_layout->addWidget(m_register_password_checker_label);
    m_register_password_check_layout->addWidget(m_register_password_checker_line_edit);

    m_register_layout->addWidget(m_register_label);
    m_register_layout->addLayout(m_register_name_layout);
    m_register_layout->addLayout(m_register_password_layout);
    m_register_layout->addLayout(m_register_password_check_layout);


    // =========================== CHECKBOXES ================================

    m_remember_me_checkbox = new QCheckBox("Remember me", this);

    // =========================== LOWER BUTTON ===============================
    m_login_button = new QPushButton("LOGIN", this);
    m_register_button = new QPushButton("REGISTER", this);
    m_register_button->setVisible(false);
    // ================================ CONNECTS ===================================

    connect(m_register_radio_button, &QRadioButton::toggled, this, [this](bool checked)
    {
        // ---- LOGIN ----
        m_login_label->setVisible(!checked);
        m_login_name_label->setVisible(!checked);
        m_login_name_line_edit->setVisible(!checked);
        m_login_password_label->setVisible(!checked);
        m_login_password_line_edit->setVisible(!checked);

        // ---- REGISTER ----
        m_register_label->setVisible(checked);
        m_register_login_name_label->setVisible(checked);
        m_register_login_name_line_edit->setVisible(checked);
        m_register_password_label->setVisible(checked);
        m_register_password_line_edit->setVisible(checked);
        m_register_password_checker_label->setVisible(checked);
        m_register_password_checker_line_edit->setVisible(checked);

        // ---- BUTTONS ----
        m_login_button->setVisible(!checked);
        m_register_button->setVisible(checked);
    });

    connect(m_login_button, &QPushButton::pressed, [this]
    {
        std::function<void(Package)> callback = [this](Package package)
        {
            on_login(std::move(package));
        };
        if (auto log = login_uc_.exec(
            m_login_name_line_edit->text().toStdString(),
            m_login_password_line_edit->text().toStdString(),
            m_remember_me_checkbox->isChecked(),
            callback);
            !log.has_value())
        {
            QMessageBox::critical(this, "Error", "Login name cannot be changed.");
        }
    });

    connect(m_register_button, &QPushButton::pressed, [this]
    {
        if (m_register_password_line_edit->text() != m_register_password_checker_line_edit->text())
        {
            QMessageBox::warning(this,"NOT EQUAL","passwords not equal");
            return;
        }

        std::function<void(Package)> callback = [this](Package package)
        {
            on_register(std::move(package));
        };

        if (auto reg = register_uc_.exec(
            m_register_login_name_line_edit->text().toStdString(),
            m_register_password_line_edit->text().toStdString(),
            m_remember_me_checkbox->isChecked(),
            callback);
            !reg.has_value())
        {
            QMessageBox::critical(this, "Error", "Register name cannot be changed.");
        }
    });

    m_main_layout->addLayout(m_radio_button_layout);
    m_main_layout->addLayout(m_login_layout);
    m_main_layout->addLayout(m_register_layout);
    m_main_layout->addWidget(m_remember_me_checkbox);
    m_main_layout->addWidget(m_login_button);
    m_main_layout->addWidget(m_register_button);

    m_root_layout->addStretch();
    m_root_layout->addWidget(m_main_groupbox);
    m_root_layout->addStretch();
}

void EntryWidget::on_login(Package package)
{
    QMetaObject::invokeMethod(this, [this,package]-> void
    {
        if (package.type == PackageType::ERR)
        {
            if (auto response = ResponseParser::parse_error(package.data); !response.has_value())
            {
                QMessageBox::critical(this, "Parse error", response.error().message.c_str());
                return;
            } else
            {
                QMessageBox::information(this, "Error", response.value().message.c_str());
                return;
            }
        }
        if (auto response = ResponseParser::parse_login(package.data); !response.has_value())
        {
            QMessageBox::critical(this, "Parse error", response.error().message.c_str());
        } else
        {
            emit login(
                response.value().id,
                response.value().login,
                response.value().admin,
                response.value().capacity,
                response.value().used_size,
                response.value().file_infos
            );
        }
    });
}

void EntryWidget::on_register(Package package)
{
    QMetaObject::invokeMethod(this, [this,package]
    {
        if (package.type == PackageType::ERR)
        {
            if (auto response = ResponseParser::parse_error(package.data); !response.has_value())
            {
                QMessageBox::critical(this, "Parse error", response.error().message.c_str());
                return;
            } else
            {
                QMessageBox::information(this, "Error", response.value().message.c_str());
                return;
            }
        }
        if (auto response = ResponseParser::parse_register(package.data); !response.has_value())
        {
            QMessageBox::critical(this, "Parse error", response.error().message.c_str());
        } else
        {
            emit login(
                response.value().id,
                response.value().login,
                response.value().admin,
                response.value().capacity,
                response.value().used_size,
                response.value().file_infos
            );
        }
    });
}
