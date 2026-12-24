//
// Created by arch on 10/22/26.
//

#include <cloudlet-client/qt-client/ui/composite-widgets/main_widget.hpp>

#include <QFileDialog>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QScrollArea>
#include <QProgressBar>
#include <QPushButton>
#include <nlohmann/json.hpp>
#include <iostream>
#include <QSplitter>
#include <QSizePolicy>

#include <cloudlet-client/qt-client/ui/composite-widgets/file_widget.hpp>
#include <cloudlet-client/core/parsers/response_parser.hpp>
#include <cloudlet-protocol/utils/bytes_cast.hpp>
#include <cloudlet-client/qt-client/ui/dialogs/account_dialog.hpp>

MainWidget::MainWidget(std::string login, std::uint32_t id, bool admin, std::uintmax_t size, std::uintmax_t used_size,
                       std::vector<FileInfo> file_infos, SendFileUC& send_file_uc, LoadFileUC& load_file_uc, QWidget *parent) :
login_(login),
id_(id),
send_file_uc_(send_file_uc),
load_file_uc_(load_file_uc),
capacity_(size),
used_size_(used_size),
file_infos_(file_infos),
QWidget(parent)
{
    m_root_layout = new QVBoxLayout(this);

    // ============ TOP ================
    m_top_layout = new QHBoxLayout();

    m_capacity_progress_bar = new ProgressWidget("Capacity: ", capacity_, this);
    m_capacity_progress_bar->updateUsedCapacity(used_size_);
    m_capacity_progress_bar->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Minimum);

    m_account_button = new QPushButton(login_.c_str(), this);
    m_account_button->setIcon(user_icon_);

    m_top_layout->addWidget(m_capacity_progress_bar);
    m_top_layout->addWidget(m_account_button);

    m_splitter = new QSplitter(Qt::Horizontal,this);

    // =========== LEFT ==============

    m_container = new QWidget();

    m_container_files = new QVBoxLayout(m_container);
    m_container_files->setAlignment(Qt::AlignTop);
    m_container_files->setSpacing(5);

    add_new_files();

    m_scroll_area = new QScrollArea(this);
    m_scroll_area->setWidget(m_container);
    m_scroll_area->setWidgetResizable(true);

    // ===============================

    // ============ RIGHT ==================
    m_menu_widget = new QWidget(this);
    m_menu_layout = new QVBoxLayout(m_menu_widget);

    m_current_file = new QLabel(this);
    m_current_file->setVisible(false);

    m_select_file = new QPushButton("Select file",this);
    m_select_file->setIcon(select_icon_);

    m_upload_file = new QPushButton("Upload file", this);
    m_upload_file->setIcon(upload_icon_);

    m_menu_layout->addWidget(m_current_file);
    m_menu_layout->addWidget(m_select_file);
    m_menu_layout->addWidget(m_upload_file);
    m_menu_layout->addStretch();

    m_loading_state_widget = new LoadingStateWidget(this);
    m_loading_state_widget->checkState();

    m_menu_layout->addWidget(m_loading_state_widget);

    // =====================================

    m_splitter->addWidget(m_scroll_area);
    m_splitter->addWidget(m_menu_widget);
    m_splitter->setStretchFactor(0,1);
    m_splitter->setStretchFactor(1,0);

    // ============== CONNECT ===============

    connect(m_account_button, &QPushButton::clicked, [this]->void
    {
        AccountDialog account_dialog = AccountDialog(id_,login_,capacity_,used_size_,this);
        account_dialog.exec();
    });

    connect(m_select_file, &QPushButton::clicked, [this]->void
    {
        current_path_ = QFileDialog::getOpenFileName(this).toStdString();
        if (current_path_ == "")
        {
            return;
        }
        QString text = "Current file: ";
        text.append(std::filesystem::path(current_path_).filename().c_str());
        m_current_file->setText(text);
        m_current_file->setVisible(true);
    });

    connect(m_upload_file, &QPushButton::clicked, [this]->void
    {
        std::error_code ec;
        const std::uintmax_t capacity = std::filesystem::file_size(current_path_, ec);
        AddedWidget added_widget = m_loading_state_widget->addLoading(m_current_file->text().toStdString(), ec ? 0 : capacity);
        added_widget.check_state_callback();
        std::function<void(Package)> callback = [this,added_widget](Package package)
        {
            added_widget.widget->deleteLater();
            added_widget.check_state_callback();
            on_upload(std::move(package));
        };
        if (auto res = send_file_uc_.exec(current_path_,capacity_,used_size_,callback,added_widget.callback); !res.has_value())
        {
            added_widget.widget->deleteLater();
            added_widget.check_state_callback();
            QMessageBox::warning(this,"Error",res.error().message.c_str());
        }
    });

    m_root_layout->addLayout(m_top_layout);
    m_root_layout->addWidget(m_splitter, 1);
}


void MainWidget::add_new_files()
{
    std::function<AddedWidget(std::string filename, std::uintmax_t size)> add_download_callback = [this](std::string filename, std::uintmax_t size)
    {
        return m_loading_state_widget->addDownloading(filename, size);
    };
    for (auto file_info : file_infos_)
    {
        QWidget *file_widget = new FileWidget(file_info.path,file_info.size,load_file_uc_,add_download_callback,file_pixmap_,m_container);
        m_container_files->addWidget(file_widget);
    }
}

void MainWidget::on_upload(Package package)
{
    QMetaObject::invokeMethod(this, [this,package]->void
    {
        if (package.type == PackageType::ERR)
        {
            if (auto parsed = ResponseParser::parse_error(package.data); !parsed.has_value())
            {
                QMessageBox::critical(this, "Parsing error", parsed.error().message.c_str());
                return;
            } else
            {
                QMessageBox::information(this, "Error", parsed.value().message.c_str());
                return;
            }
        }
        if (auto response = ResponseParser::parse_file_info(package.data); !response.has_value())
        {
            QMessageBox::critical(this, "Parsing error", response.error().message.c_str());
        } else
        {
            std::function<AddedWidget(std::string filename, std::uintmax_t size)> add_download_callback = [this](std::string filename, std::uintmax_t size)
            {
                return m_loading_state_widget->addDownloading(filename, size);
            };
            QWidget *file_widget = new FileWidget(response.value().path,
                                                  response.value().size, load_file_uc_,add_download_callback,file_pixmap_, m_container);
            m_container_files->addWidget(file_widget);
            m_current_file->setVisible(false);
            used_size_ += response.value().size;
            m_capacity_progress_bar->updateUsedCapacity(used_size_);
        }
    });
}
