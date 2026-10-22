//
// Created by arch on 10/22/26.
//

#include "server_widget.hpp"

#include <QLineEdit>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QFileDialog>
#include <CLIENT_SECRETS.hpp>
#include <QMessageBox>

ServerWidget::ServerWidget(ConfirmConfig& confirm_config, QWidget *parent) : QWidget(parent)
{
    QVBoxLayout* rootLayout = new QVBoxLayout(this);

    // ================ SERVER CONFIGURATION ENTRY ==================

    QLabel* server_label = new QLabel("SERVER SETTINGS:",this);

    // IP-LAYOUT
    QHBoxLayout* ip_layout = new QHBoxLayout();

    QLabel* ip_label = new QLabel("IP Address: ",this);

    QRegularExpression ip_rx ("^[0-9.]*$");

    QRegularExpressionValidator* ip_validator = new QRegularExpressionValidator(ip_rx,this);

    QLineEdit* ip_line_edit = new QLineEdit(this);
    ip_line_edit->setPlaceholderText("Your cloudlet server ip address...");
    ip_line_edit->setValidator(ip_validator);

    ip_layout->addWidget(ip_label);
    ip_layout->addWidget(ip_line_edit);

    // HOST-LAYOUT
    QHBoxLayout* host_layout = new QHBoxLayout();

    QLabel* host_label = new QLabel("Host");

    QRegularExpression host_rx ("^[0-9]*$");

    QRegularExpressionValidator* host_validator = new QRegularExpressionValidator(host_rx,this);

    QLineEdit* host_line_edit = new QLineEdit(this);
    host_line_edit->setPlaceholderText("Your cloudlet server host...");
    host_line_edit->setValidator(host_validator);

    host_layout->addWidget(host_label);
    host_layout->addWidget(host_line_edit);

    // CA-PATH LAYOUT
    QHBoxLayout* ca_path_layout = new QHBoxLayout();

    QLabel* ca_path_label = new QLabel("CA PATH:",this);

    QLineEdit* ca_path_line_edit = new QLineEdit(this);
    ca_path_line_edit->setText(DEFAULT_CA_PATH);

    QPushButton* ca_path_file_dialog = new QPushButton("FILE",this);

    ca_path_layout->addWidget(ca_path_label);
    ca_path_layout->addWidget(ca_path_line_edit);
    ca_path_layout->addWidget(ca_path_file_dialog);

    // =====================================================================

    QPushButton* confirm_button = new QPushButton(this);
    confirm_button->setText("Confirm");

    connect(confirm_button,&QPushButton::pressed, [=,this,&confirm_config]()
    {
        Config config{.server_ip_address = ip_line_edit->text().toStdString(),
        .server_host = static_cast<std::uint16_t>(std::stoul(host_line_edit->text().toStdString())),
        .path_to_CA = ca_path_line_edit->text().toStdString()};
        if (auto confirmed = confirm_config.exec(config); !confirmed.has_value())
        {
            QMessageBox::critical(this,"Error",confirmed.error().message.c_str());
            return;
        }
        emit confirmServer();
        // todo rework for emit
    });

    connect(ca_path_file_dialog, &QPushButton::pressed, [this,ca_path_line_edit]()
    {
        ca_path_line_edit->setText(QFileDialog::getOpenFileName(this,"Choose your CA file.", "", "*.pem"));
    });

    rootLayout->addStretch();
    rootLayout->addWidget(server_label);
    rootLayout->addLayout(ip_layout);
    rootLayout->addLayout(host_layout);
    rootLayout->addLayout(ca_path_layout);
    rootLayout->addWidget(confirm_button);
    rootLayout->addStretch();
}
