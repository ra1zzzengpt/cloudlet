#include <iostream>
#include <QApplication>
#include <QColor>
#include <QFile>
#include <QMessageBox>
#include <QPalette>
#include <QStyleFactory>
#include <cloudlet-client/qt-client/ui/composite-widgets/main_window.hpp>

#include <cloudlet-client/core/infrastructure/logs_controller.hpp>
#include <cloudlet-client/core/infrastructure/io_network_module.hpp>
#include <cloudlet-client/core/infrastructure/packages_queue.hpp>
#include <cloudlet-client/core/infrastructure/package_tracer.hpp>
#include <cloudlet-client/core/infrastructure/storage_controller.hpp>
#include <cloudlet-client/core/parsers/response_parser.hpp>
#include <cloudlet-client/core/usecases/confirm_config.hpp>
#include <cloudlet-client/core/usecases/login.hpp>
#include <cloudlet-protocol/utils/bytes_cast.hpp>

#include "cloudlet-client/core/infrastructure/auth_module.hpp"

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
    void showCriticalError(const std::string& message)
    {
        QMessageBox critical_message_box;
        critical_message_box.setWindowTitle("Critical Error");
        critical_message_box.setIcon(QMessageBox::Critical);
        critical_message_box.setText(message.c_str());
        critical_message_box.exec();
    }

    std::function<void(std::string)> error_callback = [](std::string e)->void
    {
        return showCriticalError(e);
    };
}

int main(int argc, char** args)
{
    QApplication application(argc,args);

    application.setStyle(QStyleFactory::create("Fusion"));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#0A0A0A"));
    palette.setColor(QPalette::WindowText, QColor("#FFFFFF"));
    palette.setColor(QPalette::Base, QColor("#0E0E0E"));
    palette.setColor(QPalette::AlternateBase, QColor("#121212"));
    palette.setColor(QPalette::ToolTipBase, QColor("#181818"));
    palette.setColor(QPalette::ToolTipText, QColor("#FFFFFF"));
    palette.setColor(QPalette::Text, QColor("#FFFFFF"));
    palette.setColor(QPalette::Button, QColor("#1A1A1A"));
    palette.setColor(QPalette::ButtonText, QColor("#FFFFFF"));
    palette.setColor(QPalette::BrightText, QColor("#FFFFFF"));
    palette.setColor(QPalette::Link, QColor("#FFFFFF"));
    palette.setColor(QPalette::Highlight, QColor("#3A3A3A"));
    palette.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
    palette.setColor(QPalette::PlaceholderText, QColor("#8C8C8C"));
    palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor("#5A5A5A"));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor("#5A5A5A"));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#5A5A5A"));
    application.setPalette(palette);

    QFile style_file(":/styles/dark_style.qss");
    if (style_file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        application.setStyleSheet(QString::fromUtf8(style_file.readAll()));
    }

    LogsController logs_controller{"assets/logs/logs.log"};

    PackagesQueue request_queue;
    PackageTracer package_tracer{request_queue};

    std::shared_ptr<Connection> client_connection = std::make_shared<Connection>();

    StorageController storage_controller{"assets/config/config.json"};

    IONetworkModule network_controller{client_connection,request_queue,package_tracer,storage_controller,error_callback};
    request_queue.set_wake_up_callback([&network_controller] { network_controller.wake_up(); });
    network_controller.start_handle_connection();

    AuthModule auth_module{request_queue};

    ConfirmConfig confirm_config{storage_controller,logs_controller,client_connection};
    LoginUC login{auth_module,storage_controller,logs_controller};
    RegisterUC register_uc{auth_module,storage_controller,logs_controller};
    SendFileUC send_file_uc{request_queue,logs_controller};
    LoadFileUC load_file_uc{request_queue,logs_controller};

    MainWindow main_window(send_file_uc,confirm_config,login,register_uc,load_file_uc);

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
            Config config = storage_controller.get_config();
            if (config.remember)
            {
                std::function<void(Package)> callback = [&main_window](Package package)
                {
                    QMetaObject::invokeMethod(
                        &main_window,
                        [&main_window,package]
                        {
                            if (package.type == PackageType::ERR)
                            {
                                if (auto parsed = ResponseParser::parse_error(package.data); !parsed.has_value())
                                {
                                    showCriticalError(parsed.error().message.c_str());
                                } else
                                {
                                    showCriticalError(parsed.value().message.c_str());
                                }
                            }
                            if (auto response = ResponseParser::parse_login(package.data); !response.has_value())
                            {
                                showCriticalError(response.error().message.c_str());
                            } else
                            {
                                main_window.LoadByMain(
                                    response.value().login,
                                    response.value().id,
                                    response.value().admin,
                                    response.value().capacity,
                                    response.value().used_size,
                                    response.value().file_infos
                                );
                            }
                        },
                            Qt::QueuedConnection
                        );
                };

                if (auto logged = login.exec(config.login,config.password,config.remember,callback); !logged.has_value())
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
