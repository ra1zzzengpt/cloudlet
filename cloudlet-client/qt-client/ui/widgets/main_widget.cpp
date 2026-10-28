//
// Created by arch on 10/22/26.
//

#include "main_widget.hpp"

#include <QVBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QProgressBar>
#include <QPushButton>

MainWidget::MainWidget(std::string login, std::uint32_t id, bool admin, QWidget *parent) : QWidget(parent)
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
    // todo temp
    capacity_progress_bar_->setRange(0,100);
    capacity_progress_bar_->setValue(34);
    capacity_progress_bar_->setFormat("%p%");

    top_info_layout->addWidget(id_label);
    top_info_layout->addWidget(id_label_);
    top_info_layout->addWidget(login_label);
    top_info_layout->addWidget(login_label_);
    top_info_layout->addWidget(capacity_progress_bar_);

    QHBoxLayout* lower_layout = new QHBoxLayout();

    QScrollArea* files_scroll_area = new QScrollArea(this);

    lower_layout->addWidget(files_scroll_area);

    QVBoxLayout* menu_layout = new QVBoxLayout();

    // todo mb scroll area

    QPushButton* upload_file = new QPushButton(this);

    menu_layout->addWidget(upload_file);

    lower_layout->addLayout(menu_layout);

    rootLayout->addLayout(top_info_layout);
    rootLayout->addLayout(lower_layout);
}
