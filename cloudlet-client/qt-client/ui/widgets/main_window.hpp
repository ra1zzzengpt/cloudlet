//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_MAIN_WINDOW_HPP
#define CLOUDLET_MAIN_WINDOW_HPP

#include <QVBoxLayout>
#include <QWidget>

#include "cloudlet-client/core/usecases/confirm_config.hpp"
#include "cloudlet-client/core/usecases/login.hpp"

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow(ConfirmConfig& confirm_config, LoginUC& login_uc);
signals:
    void closeApp();
public slots:
    void LoadByServerSettings();
    void LoadByEntry();
private:
    ConfirmConfig& confirm_config_;
    LoginUC& login_uc_;
    QVBoxLayout* rootLayout_;
};


#endif //CLOUDLET_MAIN_WINDOW_HPP
