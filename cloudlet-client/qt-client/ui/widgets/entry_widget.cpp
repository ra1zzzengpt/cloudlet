#include "entry_widget.hpp"

#include <QVBoxLayout>
#include <QLabel>
#include <QRadioButton>
#include <QGroupBox>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QCheckBox>

EntryWidget::EntryWidget(LoginUC& login_uc, QWidget *parent) : QWidget(parent), login_uc_(login_uc)
{
    QVBoxLayout* rootLayout = new QVBoxLayout(this);

    // ===================== MAIN GROUPBOX ==========================
    QGroupBox* main_groupbox = new QGroupBox("Authorization", this);
    main_groupbox->setAlignment(Qt::AlignCenter);

    QVBoxLayout* main_layout = new QVBoxLayout(main_groupbox);

    // ====================== RADIOBUTTONS ==========================
    QHBoxLayout* radio_button_layout = new QHBoxLayout();

    QRadioButton* login_radio_button = new QRadioButton("Login", this);
    login_radio_button->setChecked(true);
    QRadioButton* register_radio_button = new QRadioButton("Register", this);

    radio_button_layout->addWidget(login_radio_button);
    radio_button_layout->addStretch();
    radio_button_layout->addWidget(register_radio_button);

    // ========================= LOGIN LAYOUT =============================

    QVBoxLayout* login_layout = new QVBoxLayout();

    QLabel* login_label = new QLabel("Login", this);

    QHBoxLayout* login_name_layout = new QHBoxLayout();

    QLabel* login_name_label = new QLabel("Login:", this);
    QLineEdit* login_name_line_edit = new QLineEdit(this);
    login_name_line_edit->setPlaceholderText("Your cloudlet account login...");

    login_name_layout->addWidget(login_name_label);
    login_name_layout->addWidget(login_name_line_edit);

    QHBoxLayout* login_password_layout = new QHBoxLayout();

    QLabel* login_password_label = new QLabel("Password:", this);
    QLineEdit* login_password_line_edit = new QLineEdit(this);
    login_password_line_edit->setPlaceholderText("Your cloudlet account password...");

    login_password_layout->addWidget(login_password_label);
    login_password_layout->addWidget(login_password_line_edit);

    login_layout->addWidget(login_label);
    login_layout->addLayout(login_name_layout);
    login_layout->addLayout(login_password_layout);

    // ========================== REGISTER LAYOUT ============================

    QVBoxLayout* register_layout = new QVBoxLayout();

    QLabel* register_label = new QLabel("Registration", this);
    register_label->setVisible(false);

    QHBoxLayout* register_name_layout = new QHBoxLayout();

    QLabel* register_login_name_label = new QLabel("Login:", this);
    register_login_name_label->setVisible(false);
    QLineEdit* register_login_name_line_edit = new QLineEdit(this);
    register_login_name_line_edit->setPlaceholderText("Your cloudlet account login...");
    register_login_name_line_edit->setVisible(false);

    register_name_layout->addWidget(register_login_name_label);
    register_name_layout->addWidget(register_login_name_line_edit);

    QHBoxLayout* register_password_layout = new QHBoxLayout();

    QLabel* register_password_label = new QLabel("Password:", this);
    register_password_label->setVisible(false);
    QLineEdit* register_password_line_edit = new QLineEdit(this);
    register_password_line_edit->setPlaceholderText("Your cloudlet account password...");
    register_password_line_edit->setVisible(false);

    register_password_layout->addWidget(register_password_label);
    register_password_layout->addWidget(register_password_line_edit);

    QHBoxLayout* register_password_check_layout = new QHBoxLayout();

    QLabel* register_password_checker_label = new QLabel("Repeat password:", this);
    register_password_checker_label->setVisible(false);
    QLineEdit* register_password_checker_line_edit = new QLineEdit(this);
    register_password_checker_line_edit->setPlaceholderText("Repeat your cloudlet account password...");
    register_password_checker_line_edit->setVisible(false);

    register_password_check_layout->addWidget(register_password_checker_label);
    register_password_check_layout->addWidget(register_password_checker_line_edit);

    register_layout->addWidget(register_label);
    register_layout->addLayout(register_name_layout);
    register_layout->addLayout(register_password_layout);
    register_layout->addLayout(register_password_check_layout);


    // =========================== CHECKBOXES ================================

    QCheckBox* remember_me_checkbox = new QCheckBox("Remember me", this);

    // =========================== LOWER BUTTON ===============================
    QPushButton* login_button = new QPushButton("LOGIN", this);
    QPushButton* register_button = new QPushButton("REGISTER", this);
    register_button->setVisible(false);
    // ================================ CONNECTS ===================================

    connect(register_radio_button, &QRadioButton::toggled, this,
    [login_label,
     login_name_label, login_name_line_edit,
     login_password_label, login_password_line_edit,
     register_label,
     register_login_name_label, register_login_name_line_edit,
     register_password_label, register_password_line_edit,
     register_password_checker_label, register_password_checker_line_edit,
     login_button, register_button, remember_me_checkbox](bool checked)
    {
        // ---- LOGIN ----
        login_label->setVisible(!checked);
        login_name_label->setVisible(!checked);
        login_name_line_edit->setVisible(!checked);
        login_password_label->setVisible(!checked);
        login_password_line_edit->setVisible(!checked);

        // ---- REGISTER ----
        register_label->setVisible(checked);
        register_login_name_label->setVisible(checked);
        register_login_name_line_edit->setVisible(checked);
        register_password_label->setVisible(checked);
        register_password_line_edit->setVisible(checked);
        register_password_checker_label->setVisible(checked);
        register_password_checker_line_edit->setVisible(checked);

        // ---- BUTTONS ----
        login_button->setVisible(!checked);
        register_button->setVisible(checked);
    });

    connect(login_button, &QPushButton::pressed, [this,login_name_line_edit,login_password_line_edit]
    {
        if (auto log = login_uc_.exec(login_name_line_edit->text().toStdString(),login_password_line_edit->text().toStdString()); !log.has_value())
        {
            QMessageBox::critical(this, "Error", "Login name cannot be changed.");
        }
    });

    main_layout->addLayout(radio_button_layout);
    main_layout->addLayout(login_layout);
    main_layout->addLayout(register_layout);
    main_layout->addWidget(remember_me_checkbox);
    main_layout->addWidget(login_button);
    main_layout->addWidget(register_button);

    rootLayout->addStretch();
    rootLayout->addWidget(main_groupbox);
    rootLayout->addStretch();
}
