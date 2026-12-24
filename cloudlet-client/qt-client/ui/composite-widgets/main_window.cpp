#include <cloudlet-client/qt-client/ui/composite-widgets/main_window.hpp>

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

#include <cloudlet-client/qt-client/ui/composite-widgets/entry_widget.hpp>
#include <cloudlet-client/qt-client/ui/composite-widgets/main_widget.hpp>
#include <cloudlet-client/qt-client/ui/composite-widgets/server_widget.hpp>

MainWindow::MainWindow(SendFileUC& send_file_uc,
                       ConfirmConfig& confirm_config,
                       LoginUC& login_uc,
                       RegisterUC& register_uc,
                       LoadFileUC& load_file_uc) :
send_file_uc_(send_file_uc),
confirm_config_(confirm_config),
login_uc_(login_uc),
register_uc_(register_uc),
load_file_uc_(load_file_uc)
{
    m_root_layout = new QVBoxLayout(this);

    // ========================= TOP LAYOUT ==============================
    m_top_layout = new QHBoxLayout();

    m_icon_label = new QLabel(this);
    m_cloudlet_icon = QPixmap(":/icons/cloudlet_icon.png");

    m_cloudlet_label = new QLabel("Cloudlet",this);
    m_cloudlet_label->setObjectName("TopRootLabel");

    m_exit_button = new QPushButton("X",this);

    m_icon_label->setPixmap(m_cloudlet_icon.scaled(m_cloudlet_label->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    m_top_layout->addWidget(m_icon_label);
    m_top_layout->addWidget(m_cloudlet_label);
    m_top_layout->addStretch();
    m_top_layout->addWidget(m_exit_button);
    // ======================================================================

    // ========================= CONNECT ===================================
    connect(m_exit_button,&QPushButton::pressed, [this]->void
    {
        emit closeApp();
    });

    m_root_layout->addLayout(m_top_layout);
}

void MainWindow::LoadByServerSettings()
{
    ServerWidget* server_widget = new ServerWidget(confirm_config_,this);
    connect(server_widget,&ServerWidget::confirmServer,[this,server_widget]->void
    {
        server_widget->deleteLater();
        LoadByEntry();
    });
    m_root_layout->addWidget(server_widget);
}

void MainWindow::LoadByEntry()
{
    EntryWidget* entry_widget = new EntryWidget(login_uc_,register_uc_,this);
    connect(entry_widget, &EntryWidget::login, [this, entry_widget](std::uint32_t id, std::string login, bool admin, std::uintmax_t size, std::uintmax_t used_size, std::vector<FileInfo> file_infos)
    {
        entry_widget->deleteLater();
        LoadByMain(login,id,admin,size,used_size,file_infos);
    });
    m_root_layout->addWidget(entry_widget);
}

void MainWindow::LoadByMain(std::string login, std::uint32_t id, bool admin, std::uintmax_t size, std::uintmax_t used_size, std::vector<FileInfo> file_infos)
{
    MainWidget* main_widget = new MainWidget(login,id,admin,size,used_size,file_infos,send_file_uc_,load_file_uc_,this);
    m_root_layout->addWidget(main_widget);
}
