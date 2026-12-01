//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_ENTRY_WIDGET_HPP
#define CLOUDLET_ENTRY_WIDGET_HPP
#include <QWidget>

#include "cloudlet-client/core/gateways/i_configuration_gateway.hpp"
#include "cloudlet-client/core/usecases/login.hpp"
#include "cloudlet-client/core/usecases/register.hpp"


class EntryWidget : public QWidget
{
    Q_OBJECT
public:
    explicit EntryWidget(IConfigurationGateway& configuration_gateway, LoginUC& login_uc, RegisterUC& register_uc, QWidget* parent);
signals:
    void login(std::uint32_t id, std::string login, /*std::uint32_t capacity,*/ bool admin, std::uintmax_t size, std::uintmax_t used_size);
private:
    LoginUC& login_uc_;
    RegisterUC& register_uc_;
    IConfigurationGateway& configuration_gateway_;
};


#endif //CLOUDLET_ENTRY_WIDGET_HPP
