//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_MAIN_WINDOW_HPP
#define CLOUDLET_MAIN_WINDOW_HPP

#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPixmap>

#include <cloudlet-client/core/usecases/confirm_config.hpp>
#include <cloudlet-client/core/usecases/load_file.hpp>
#include <cloudlet-client/core/usecases/login.hpp>
#include <cloudlet-client/core/usecases/register.hpp>
#include <cloudlet-client/core/usecases/send_file.hpp>
#include <cloudlet-client/core/domain/file_info.hpp>

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow(SendFileUC& send_file_uc, ConfirmConfig& confirm_config, LoginUC& login_uc, RegisterUC& register_uc, LoadFileUC& load_file_uc);
signals:
    void closeApp();
public slots:
    void LoadByServerSettings();
    void LoadByEntry();
    void LoadByMain(std::string login, std::uint32_t id, bool admin, std::uintmax_t size, std::uintmax_t used_size, std::vector<FileInfo> file_infos);
private:
    // MEMBERS
    QVBoxLayout* m_root_layout;
    QHBoxLayout* m_top_layout;
    QLabel* m_icon_label;
    QPixmap m_cloudlet_icon;
    QLabel* m_cloudlet_label;
    QPushButton* m_exit_button;

    // PRIVATE VARIABLES
    ConfirmConfig& confirm_config_;
    SendFileUC& send_file_uc_;
    LoadFileUC& load_file_uc_;
    LoginUC& login_uc_;
    RegisterUC& register_uc_;
};


#endif //CLOUDLET_MAIN_WINDOW_HPP
