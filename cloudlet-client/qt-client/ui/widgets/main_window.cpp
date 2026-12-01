#include "main_window.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

#include "entry_widget.hpp"
#include "main_widget.hpp"
#include "server_widget.hpp"

MainWindow::MainWindow(IConfigurationGateway& config_gateway,SendFileUC& send_file_uc, ConfirmConfig& confirm_config, LoginUC& login_uc, RegisterUC& register_uc) : send_file_uc_(send_file_uc), confirm_config_(confirm_config), login_uc_(login_uc), register_uc_(register_uc), config_gateway_(config_gateway)
{
    rootLayout_ = new QVBoxLayout(this);

    // ========================= TOP LAYOUT ==============================
    QHBoxLayout* top_layout = new QHBoxLayout();

    QLabel* cloudlet_label = new QLabel("Cloudlet",this);
    cloudlet_label->setObjectName("TopRootLabel");

    QPushButton* exit_button = new QPushButton("X",this);

    top_layout->addWidget(cloudlet_label);
    top_layout->addStretch();
    top_layout->addWidget(exit_button);
    // ======================================================================

    // ========================= CONNECT ===================================
    connect(exit_button,&QPushButton::pressed, [this]()
    {
        emit closeApp();
    });

    rootLayout_->addLayout(top_layout);
}

void MainWindow::LoadByServerSettings()
{
    ServerWidget* server_widget = new ServerWidget(confirm_config_,this);
    connect(server_widget,&ServerWidget::confirmServer,[this,server_widget]()
    {
        server_widget->deleteLater();
        LoadByEntry();
    });
    rootLayout_->addWidget(server_widget);
}

void MainWindow::LoadByEntry()
{
    EntryWidget* entry_widget = new EntryWidget(config_gateway_,login_uc_,register_uc_,this);
    connect(entry_widget, &EntryWidget::login, [this, entry_widget](std::uint32_t id, std::string login, bool admin, std::uintmax_t size, std::uintmax_t used_size)
    {
        entry_widget->deleteLater();
        LoadByMain(login,id,admin,size,used_size);
    });
    rootLayout_->addWidget(entry_widget);
}

void MainWindow::LoadByMain(std::string login, std::uint32_t id, bool admin, std::uintmax_t size, std::uintmax_t used_size)
{
    MainWidget* main_widget = new MainWidget(login,id,admin,size,used_size,send_file_uc_,this);
    rootLayout_->addWidget(main_widget);
}
