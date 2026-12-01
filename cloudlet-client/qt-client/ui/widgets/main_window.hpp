//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_MAIN_WINDOW_HPP
#define CLOUDLET_MAIN_WINDOW_HPP

#include <QVBoxLayout>
#include <QWidget>

#include "cloudlet-client/core/usecases/confirm_config.hpp"
#include "cloudlet-client/core/usecases/login.hpp"
#include "cloudlet-client/core/usecases/register.hpp"
#include "cloudlet-client/core/usecases/send_file.hpp"

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow(IConfigurationGateway& config_gateway, SendFileUC& send_file_uc, ConfirmConfig& confirm_config, LoginUC& login_uc, RegisterUC& register_uc);
signals:
    void closeApp();
public slots:
    void LoadByServerSettings();
    void LoadByEntry();
    void LoadByMain(std::string login, std::uint32_t id, bool admin, std::uintmax_t size, std::uintmax_t used_size);
private:
    ConfirmConfig& confirm_config_;
    SendFileUC& send_file_uc_;
    LoginUC& login_uc_;
    QVBoxLayout* rootLayout_;
    RegisterUC& register_uc_;
    IConfigurationGateway& config_gateway_;
};


#endif //CLOUDLET_MAIN_WINDOW_HPP
