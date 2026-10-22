#include "main_window.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

#include "entry_widget.hpp"
#include "server_widget.hpp"

MainWindow::MainWindow(ConfirmConfig& confirm_config, LoginUC& login_uc) : confirm_config_(confirm_config), login_uc_(login_uc)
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
    rootLayout_->addWidget(server_widget);
}

void MainWindow::LoadByEntry()
{
    EntryWidget* entry_widget = new EntryWidget(login_uc_,this);
    rootLayout_->addWidget(entry_widget);
}
