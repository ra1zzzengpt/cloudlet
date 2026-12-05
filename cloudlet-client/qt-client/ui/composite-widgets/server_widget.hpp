//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_SERVER_WIDGET_HPP
#define CLOUDLET_SERVER_WIDGET_HPP

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>
#include <QWidget>

#include <cloudlet-client/core/usecases/confirm_config.hpp>

class ServerWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ServerWidget(ConfirmConfig& confirm_config, QWidget* parent);
signals:
    void confirmServer();
private:
    QVBoxLayout* m_root_layout;

    // SERVER CONFIGURATION ENTRY
    QLabel* m_server_label;

    // IP-LAYOUT
    QHBoxLayout* m_ip_layout;
    QLabel* m_ip_label;
    QRegularExpressionValidator* m_ip_validator;
    QLineEdit* m_ip_line_edit;

    // HOST-LAYOUT
    QHBoxLayout* m_host_layout;
    QLabel* m_host_label;
    QRegularExpressionValidator* m_host_validator;
    QLineEdit* m_host_line_edit;

    // CA-PATH LAYOUT
    QHBoxLayout* m_ca_path_layout;
    QLabel* m_ca_path_label;
    QLineEdit* m_ca_path_line_edit;
    QPushButton* m_ca_path_file_dialog;

    QPushButton* m_confirm_button;

    // PRIVATE VARIABLES
    ConfirmConfig& confirm_config_;
};


#endif //CLOUDLET_SERVER_WIDGET_HPP
