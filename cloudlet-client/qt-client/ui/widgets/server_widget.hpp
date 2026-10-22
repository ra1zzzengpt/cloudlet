//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_SERVER_WIDGET_HPP
#define CLOUDLET_SERVER_WIDGET_HPP

#include <QWidget>

#include "cloudlet-client/core/usecases/confirm_config.hpp"

class ServerWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ServerWidget(ConfirmConfig& confirm_config,/* todo will be UC for set configuration server */ QWidget* parent);
signals:
    void confirmServer();
};


#endif //CLOUDLET_SERVER_WIDGET_HPP
