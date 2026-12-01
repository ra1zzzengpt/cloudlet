//
// Created by arch on 10/22/26.
//

#include "main_widget.hpp"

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

#include "file_widget.hpp"
#include "cloudlet-protocol/utils/bytes_cast.hpp"

MainWidget::MainWidget(std::string login, std::uint32_t id, bool admin, std::uintmax_t size, std::uintmax_t used_size, SendFileUC& send_file_uc, QWidget *parent) : send_file_uc_(send_file_uc), global_size_(size), used_size_(used_size) , QWidget(parent)
{
    QVBoxLayout* rootLayout = new QVBoxLayout(this);

    QHBoxLayout* top_info_layout = new QHBoxLayout();

    QLabel* id_label = new QLabel(this);
    id_label->setText("ID: ");
    id_label_ = new QLabel(this);
    id_label_->setText(std::to_string(id).c_str());

    QLabel* login_label = new QLabel(this);
    login_label->setText("LOGIN");
    login_label_ = new QLabel(this);
    login_label_->setText(login.c_str());

    capacity_progress_bar_ = new QProgressBar(this);
    capacity_progress_bar_->setRange(0,100);
    refresh_progress_bar();

    top_info_layout->addWidget(id_label);
    top_info_layout->addWidget(id_label_);
    top_info_layout->addWidget(login_label);
    top_info_layout->addWidget(login_label_);
    top_info_layout->addWidget(capacity_progress_bar_);


    QSplitter* splitter = new QSplitter(Qt::Horizontal,this);

    QWidget* container = new QWidget();

    container_files_ = new QVBoxLayout(container);
    container_files_->setAlignment(Qt::AlignTop);
    container_files_->setSpacing(5);

    QScrollArea* scroll_area = new QScrollArea(this);
    scroll_area->setWidget(container);
    scroll_area->setWidgetResizable(true);

    QWidget* menu_widget = new QWidget(this);
    QVBoxLayout* menu_layout = new QVBoxLayout(menu_widget);

    // todo mb scroll area

    QLabel* current_file = new QLabel(this);
    current_file->setVisible(false);

    QPushButton* select_file = new QPushButton("Select file",this);

    QPushButton* upload_file = new QPushButton("Upload file", this);
    upload_file->setFixedSize(QSize{200,20});

    menu_layout->addWidget(current_file);
    menu_layout->addWidget(select_file);
    menu_layout->addWidget(upload_file);
    menu_layout->addStretch();

    QWidget* loading_widget = new QWidget(this);
    QVBoxLayout* loading_layout = new QVBoxLayout(loading_widget);

    QProgressBar* loading_progress_bar = new QProgressBar(loading_widget);
    loading_progress_bar->setRange(0,100);

    loading_layout->addWidget(loading_progress_bar);

    loading_widget->setVisible(false);
    menu_layout->addWidget(loading_widget);

    splitter->addWidget(scroll_area);
    splitter->addWidget(menu_widget);

    splitter->setStretchFactor(0,1);
    splitter->setStretchFactor(1,0);

    connect(select_file, &QPushButton::clicked, [this,current_file]()
    {
        current_path_ = QFileDialog::getOpenFileName(this).toStdString();
        if (current_path_ == "")
        {
            return;
        }
        QString text = "Current file: ";
        text.append(std::filesystem::path(current_path_).filename().c_str());
        current_file->setText(text);
        current_file->setVisible(true);
    });

    connect(upload_file, &QPushButton::clicked, [this,container,current_file,loading_widget,loading_progress_bar]()
    {
        std::function<void(Package&)> callback = [this,container,current_file,loading_widget](Package& package)
        {
            std::string raw = bytesToString(package.data);
            loading_widget->setVisible(false);
            QMetaObject::invokeMethod(this,[this,container,raw,current_file]()
            {
                try
                {
                    nlohmann::json json = nlohmann::json::parse(raw);
                    std::uintmax_t current_size = json["size"].get<std::uintmax_t>();
                    QWidget *file_widget = new FileWidget(json["path"].get<std::string>(),
                                                          current_size, container);
                    container_files_->addWidget(file_widget);
                    current_file->setVisible(false);
                    used_size_ += current_size;
                    refresh_progress_bar();
                } catch (nlohmann::json::exception &e)
                {
                    QMessageBox::warning(this, "Error", e.what());
                }
            });
        };
        std::function<void(std::uintmax_t,std::uintmax_t)> loading_callback = [loading_progress_bar](std::uintmax_t full_value, std::uintmax_t new_value)
        {
            // todo create smart translator to Kb Mb Gb...
            QMetaObject::invokeMethod(loading_progress_bar,[loading_progress_bar,full_value,new_value]()
            {
                loading_progress_bar->setValue(
                full_value == 0 ? 0 : static_cast<int>(static_cast<double>(new_value) * 100.0 / static_cast<double>(full_value)));
            loading_progress_bar->setFormat(
                QString("%1/%2 Byte (%p%)")
                .arg(static_cast<double>(new_value),0,'f',1)
                .arg(static_cast<double>(full_value),0,'f',1)
                );
            });
        };
        if (auto res = send_file_uc_.exec(current_path_,global_size_,used_size_,callback,loading_callback); !res.has_value())
        {
            QMessageBox::warning(this,"Error",res.error().message.c_str());
        } else
        {
            loading_widget->setVisible(true);
        }
    });

    rootLayout->addLayout(top_info_layout);
    rootLayout->addWidget(splitter);
}

void MainWidget::refresh_progress_bar()
{
    capacity_progress_bar_->setValue(
    global_size_ == 0
        ? 0
        : static_cast<int>(static_cast<double>(used_size_) * 100.0 / static_cast<double>(global_size_)));

    capacity_progress_bar_->setFormat(
        QString("%1/%2 GB (%p%)")
            .arg(static_cast<double>(used_size_) / (1024 * 1024 * 1024), 0, 'f', 1)
            .arg(static_cast<double>(global_size_) / (1024 * 1024 * 1024), 0, 'f', 1));
}
