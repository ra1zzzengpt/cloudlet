#include <QApplication>
#include <QMessageBox>
#include <ui/widgets/main_window.hpp>

#include "CLIENT_SECRETS.hpp"
#include "cloudlet-client/core/infrastructure/logs_controller.hpp"
#include "cloudlet-client/core/infrastructure/network_controller.hpp"
#include "cloudlet-client/core/infrastructure/storage_controller.hpp"
#include "cloudlet-client/core/usecases/confirm_config.hpp"
#include "cloudlet-client/core/usecases/login.hpp"

int main(int argc, char** args)
{
    QApplication application(argc,args);

    LogsController logs_controller{DEFAULT_LOGS_PATH};

    NetworkController network_controller;

    StorageController storage_controller{DEFAULT_CONFIG_PATH};

    ConfirmConfig confirm_config{storage_controller,logs_controller,network_controller};
    LoginUC login{network_controller};

    MainWindow main_window(confirm_config,login);

    if (auto loaded = storage_controller.load_config(); !loaded.has_value())
    {
        QMessageBox::critical(nullptr, "Error", loaded.error().message.c_str());
        return EXIT_FAILURE;
    }

    if (!storage_controller.config_has_defaults())
    {
        if (auto connected = network_controller.connect(storage_controller.get_config().path_to_CA,
            storage_controller.get_config().server_ip_address, storage_controller.get_config().server_host);
            !connected.has_value())
        {
            QMessageBox::warning(nullptr,"Error", connected.error().message.c_str());
            main_window.LoadByServerSettings();
        } else
        {
            main_window.LoadByEntry();
        }
    } else
    {
        main_window.LoadByServerSettings();
    }

    QObject::connect(&main_window,&MainWindow::closeApp,[]
    {
        QApplication::closeAllWindows();
    });
    main_window.show();
    QApplication::exec();
    return EXIT_SUCCESS;
}
