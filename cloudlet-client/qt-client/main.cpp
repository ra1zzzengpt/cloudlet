#include <iostream>
#include <QApplication>
#include <QMessageBox>
#include <ui/widgets/main_window.hpp>

#include "cloudlet-client/core/infrastructure/logs_controller.hpp"
#include "cloudlet-client/core/infrastructure/network_controller.hpp"
#include "cloudlet-client/core/infrastructure/packages_queue.hpp"
#include "cloudlet-client/core/infrastructure/package_tracer.hpp"
#include "cloudlet-client/core/infrastructure/storage_controller.hpp"
#include "cloudlet-client/core/usecases/confirm_config.hpp"
#include "cloudlet-client/core/usecases/login.hpp"
#include "cloudlet-protocol/utils/bytes_cast.hpp"

//                   ⢀⣀⣀⣀⣀⣀
//                ⡠⠔⠉⠁     ⠉⠑⢄ ⢀⣀⣤⣤⣤⣤⣄⣀
//              ⢀⠎            ⠑⡄⠉⠉⠉⠉⠳⣌⠉⣷      ⢀⣠⣤⣤⣤⣀⡀   ⢠⣤⡄                          ⢠⣤⡄ ⢠⣤⡄
//        ⢀⠔⠊⠉⠉⠉⠁              ⢱   ⢀⡴⠋⢠⡟    ⢀⣶⣿⠿⠛⠛⠻⢿⣿⣦  ⢸⣿⡇                          ⢸⣿⡇ ⢸⣿⡇           ⢸⣿⣷
//       ⡰⠁                    ⠘⣤⣤⡴⠋⣀⡴⠋    ⢀⣿⣿⠃     ⠹⠿⠇ ⢸⣿⡇  ⣀⣤⣶⣶⣶⣤⡀  ⣶⣶   ⢰⣶⣶  ⣠⣴⣶⣶⣤⣸⣿⡇ ⢸⣿⡇  ⣀⣤⣶⣶⣦⣄  ⣶⣾⣿⣿⣶⡆
//    ⡠⠔⠒⠁                  ⣀⢤⣲⡽⠛⢁⣤⡾⠝⢄     ⢸⣿⣿          ⢸⣿⡇ ⣰⣿⡟⠉⠉⠙⢿⣿⡄ ⣿⣿   ⢸⣿⣿ ⣰⣿⡟⠉⠉⠙⢿⣿⡇ ⢸⣿⡇ ⣰⣿⠏⠉⠈⠙⢿⣷⡀ ⢸⣿⣿
//   ⢰⠁                ⣀⡠⣤⣶⠿⠞⢋⣡⡴⡾⠟⠉   ⢱    ⠘⣿⣿⡀     ⢠⣤⡄ ⢸⣿⡇ ⣿⣿    ⢸⣿⡇ ⣿⣿   ⢸⣿⣿ ⣿⣿    ⢸⣿⡇ ⢸⣿⡇ ⣿⣿⠿⠿⠿⠿⠿⠿⠇ ⢸⣿⣿
// ⢀⣆⠘⣄          ⣀⣀⣤⣴⣶⠿⠞⠛⢉⣠⡴⣶⠯⠓⠉       ⡇    ⠙⣿⣷⣤⣀⣀⣀⣴⣿⡿⠁ ⢸⣿⡇ ⠹⣿⣧⣀⣀⣠⣾⣿⠃ ⢿⣿⣆⣀⣀⣼⣿⣿ ⠻⣿⣧⣀⣀⣠⣾⣿⡇ ⢸⣿⡇ ⠹⣿⣦⣀ ⣀⣴⣶  ⢸⣿⣿⡀
// ⠸⣏⠳⣤⣉⣒⣒⣒⣒⣶⣭⠿⠿⠞⠛⠉⢁⣀⣤⢶⡾⠯⠓⠉          ⡰⠁      ⠈⠙⠻⠿⠿⠿⠛⠋   ⠸⠿⠇  ⠉⠛⠿⠿⠿⠛⠁  ⠈⠛⠿⠿⠟⠹⠿⠿  ⠙⠻⠿⠿⠛⠹⠿⠇ ⠸⠿⠇  ⠉⠛⠿⠿⠿⠛⠁   ⠛⠿⠿⠇
//  ⠙⢦⣄⣉⠉⠉⠉⠉⢉⣀⣀⣠⣤⣴⣶⡻⠯⠛⠉⠁           ⢀⡠⠔⠁
//    ⠈⠉⠛⠛⠛⠛⠋⠉⠉⠁  ⠈⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠉⠁
//
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
//                              W E L C O M E   T O   C L O U D L E T   v0.0.1
//

namespace
{
    void showCriticalError(const QString& message)
    {
        QMessageBox critical_message_box;
        critical_message_box.setWindowTitle("Critical Error");
        critical_message_box.setIcon(QMessageBox::Critical);
        critical_message_box.setText(message);
        critical_message_box.exec();
    }
}

int main(int argc, char** args)
{
    QApplication application(argc,args);

    LogsController logs_controller{"assets/logs/logs.log"};

    PackagesQueue request_queue;
    PackageTracer package_tracer{request_queue};

    std::shared_ptr<Connection> client_connection = std::make_shared<Connection>();

    StorageController storage_controller{"assets/config/config.json"};

    NetworkController network_controller{client_connection,request_queue,package_tracer,storage_controller};
    request_queue.set_wake_up_callback([&network_controller] { network_controller.wake_up(); });

    ConfirmConfig confirm_config{storage_controller,logs_controller,client_connection,network_controller};
    LoginUC login{network_controller};
    RegisterUC register_uc{network_controller};
    SendFileUC send_file_uc{request_queue};

    MainWindow main_window(storage_controller,send_file_uc,confirm_config,login,register_uc);

    if (auto loaded = storage_controller.load_config(); !loaded.has_value())
    {
        QMessageBox::critical(nullptr, "Error", loaded.error().message.c_str());
        return EXIT_FAILURE;
    }

    if (!storage_controller.config_has_defaults())
    {
        if (auto connected = client_connection->connect(storage_controller.get_config().path_to_CA,
            storage_controller.get_config().server_ip_address, storage_controller.get_config().server_host);
            !connected.has_value())
        {
            showCriticalError(connected.error().message.c_str());
            main_window.LoadByServerSettings();
        } else
        {
            network_controller.start_handle_connection();
            Config config = storage_controller.get_config();
            if (config.remember)
            {
                std::function<void(Package&)> pkg_callback = [&main_window](Package& package)
                {
                    std::string pkg_text = bytesToString(package.data);

                    QMetaObject::invokeMethod(
                        &main_window,
                        [&main_window, pkg_text = std::move(pkg_text)]
                        {
                            try
                            {
                                nlohmann::json parsed = nlohmann::json::parse(pkg_text);

                                main_window.LoadByMain(
                                    parsed["login"].get<std::string>(),
                                    parsed["id"].get<std::uint32_t>(),
                                    parsed["admin"].get<bool>(),
                                    parsed["size"].get<std::uintmax_t>(),
                                    parsed["used_size"].get<std::uintmax_t>()
                                );
                            }
                            catch (const nlohmann::json::exception& e)
                            {
                                showCriticalError(e.what());
                            }
                        },
                        Qt::QueuedConnection
                    );
                };
                if (auto logged = login.exec(config.login,config.password,pkg_callback); !logged.has_value())
                {
                    showCriticalError(logged.error().message.c_str());
                }
            } else
            {
                main_window.LoadByEntry();
            }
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
