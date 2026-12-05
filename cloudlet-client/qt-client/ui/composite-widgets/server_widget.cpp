//
// Created by arch on 10/22/26.
//

#include <cloudlet-client/qt-client/ui/composite-widgets/server_widget.hpp>

#include <QLineEdit>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QFileDialog>
#include <QMessageBox>

ServerWidget::ServerWidget(ConfirmConfig& confirm_config, QWidget *parent) : QWidget(parent), confirm_config_(confirm_config)
{
    m_root_layout = new QVBoxLayout(this);

    // ================ SERVER CONFIGURATION ENTRY ==================

    m_server_label = new QLabel("SERVER SETTINGS:",this);

    // IP-LAYOUT
    m_ip_layout = new QHBoxLayout();

    m_ip_label = new QLabel("IP Address: ",this);

    QRegularExpression ip_rx ("^[0-9.]*$");

    m_ip_validator = new QRegularExpressionValidator(ip_rx,this);

    m_ip_line_edit = new QLineEdit(this);
    m_ip_line_edit->setPlaceholderText("Your cloudlet server ip address...");
    m_ip_line_edit->setValidator(m_ip_validator);

    m_ip_layout->addWidget(m_ip_label);
    m_ip_layout->addWidget(m_ip_line_edit);

    // HOST-LAYOUT
    m_host_layout = new QHBoxLayout();

    m_host_label = new QLabel("Host");

    QRegularExpression host_rx ("^[0-9]*$");

    m_host_validator = new QRegularExpressionValidator(host_rx,this);

    m_host_line_edit = new QLineEdit(this);
    m_host_line_edit->setPlaceholderText("Your cloudlet server host...");
    m_host_line_edit->setValidator(m_host_validator);

    m_host_layout->addWidget(m_host_label);
    m_host_layout->addWidget(m_host_line_edit);

    // CA-PATH LAYOUT
    m_ca_path_layout = new QHBoxLayout();

    m_ca_path_label = new QLabel("CA PATH:",this);

    m_ca_path_line_edit = new QLineEdit(this);

    m_ca_path_file_dialog = new QPushButton("FILE",this);

    m_ca_path_layout->addWidget(m_ca_path_label);
    m_ca_path_layout->addWidget(m_ca_path_line_edit);
    m_ca_path_layout->addWidget(m_ca_path_file_dialog);

    // =====================================================================

    m_confirm_button = new QPushButton(this);
    m_confirm_button->setText("Confirm");

    connect(m_confirm_button,&QPushButton::pressed, [this]()
    {
        Config config{.server_ip_address = m_ip_line_edit->text().toStdString(),
        .server_host = static_cast<std::uint16_t>(std::stoul(m_host_line_edit->text().toStdString())),
        .path_to_CA = m_ca_path_line_edit->text().toStdString()};
        if (auto confirmed = confirm_config_.exec(config); !confirmed.has_value())
        {
            QMessageBox::critical(this,"Error",confirmed.error().message.c_str());
            return;
        }
        emit confirmServer();
    });

    connect(m_ca_path_file_dialog, &QPushButton::pressed, [this]()
    {
        m_ca_path_line_edit->setText(QFileDialog::getOpenFileName(this,"Choose your CA file.", "", "*.pem"));
    });

    m_root_layout->addStretch();
    m_root_layout->addWidget(m_server_label);
    m_root_layout->addLayout(m_ip_layout);
    m_root_layout->addLayout(m_host_layout);
    m_root_layout->addLayout(m_ca_path_layout);
    m_root_layout->addWidget(m_confirm_button);
    m_root_layout->addStretch();
}
