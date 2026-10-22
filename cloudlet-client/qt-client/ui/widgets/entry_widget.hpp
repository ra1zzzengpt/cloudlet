//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_ENTRY_WIDGET_HPP
#define CLOUDLET_ENTRY_WIDGET_HPP
#include <QWidget>

#include "cloudlet-client/core/usecases/login.hpp"


class EntryWidget : public QWidget
{
    Q_OBJECT
public:
    explicit EntryWidget(LoginUC& login_uc,QWidget* parent);
private:
    LoginUC& login_uc_;
};


#endif //CLOUDLET_ENTRY_WIDGET_HPP
