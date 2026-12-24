#include <cloudlet-client/qt-client/ui/dialogs/file_dialog.hpp>

#include <iostream>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>

#include <cloudlet-client/core/parsers/response_parser.hpp>
#include <cloudlet-client/core/utils/unit_scaling.hpp>
#include <cloudlet-client/qt-client/ui/widgets/progress_widget.hpp>

// todo add more info
FileDialog::FileDialog(std::string filename, std::uintmax_t size, LoadFileUC& load_file_uc,
    std::function<AddedWidget(std::string filename, std::uintmax_t size)> add_download,
    QPixmap& file_pixmap,
    QWidget *parent) : load_file_uc_(load_file_uc),
filename_(filename),
size_(size),
add_download_(add_download),
QDialog(parent),
parent_(parent),
file_pixmap_(file_pixmap)
{
    this->setFixedSize(QSize(300,300));
    m_root_layout = new QVBoxLayout(this);

    m_top_layout = new QHBoxLayout();
    m_top_layout->addStretch();
    m_exit_button = new QPushButton("X",this);
    m_top_layout->addWidget(m_exit_button);

    m_icon_label = new QLabel(this);
    m_icon_label->setPixmap(file_pixmap_.scaled(m_icon_label->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    m_icon_label->setAlignment(Qt::AlignCenter);

    m_name = new QLabel(filename_.c_str(),this);
    m_name->setAlignment(Qt::AlignCenter);
    m_name->setContentsMargins(0,0,0,0);
    
    m_size = new QLabel(unit_scaling(size_).to_string().c_str(),this);
    m_size->setAlignment(Qt::AlignCenter);
    m_size->setContentsMargins(0,0,0,0);

    m_download_button = new QPushButton("Download",this);

    m_root_layout->addLayout(m_top_layout);
    m_root_layout->addWidget(m_icon_label);
    m_root_layout->addWidget(m_name);
    m_root_layout->addWidget(m_size);
    m_root_layout->addWidget(m_download_button);

    connect(m_exit_button, &QPushButton::clicked, [this]->void
    {
        this->deleteLater();
    });

    connect(m_download_button, &QPushButton::clicked, [this]->void
    {
        AddedWidget added_widget = add_download_(filename_,size_);
        added_widget.check_state_callback();
        std::function<void(Package)> callback = [this,added_widget](Package package)
        {
            added_widget.widget->deleteLater();
            added_widget.check_state_callback();
            on_download(std::move(package));
        };
        if (auto loaded = load_file_uc_.exec(filename_,callback,added_widget.callback); !loaded)
        {
            added_widget.widget->deleteLater();
            added_widget.check_state_callback();
            QMessageBox::information(parent_,"Error",loaded.error().message.c_str());
        }
    });
}

void FileDialog::on_download(Package package)
{
    QMetaObject::invokeMethod(parent_, [this,package]-> void
    {
        if (package.type == PackageType::ERR)
        {
            if (auto parsed = ResponseParser::parse_error(package.data); !parsed.has_value())
            {
                QMessageBox::critical(parent_, "Parsing error", parsed.error().message.c_str());
                return;
            } else
            {
                QMessageBox::information(parent_, "Error", parsed.error().message.c_str());
                return;
            }
        }
        if (auto parsed = ResponseParser::parse_file(package.data); !parsed.has_value())
        {
            QMessageBox::critical(parent_, "Parsing error", parsed.error().message.c_str());
        } else
        {
            QMessageBox::information(parent_, "Downloaded", parsed.value().path.c_str());
        }
    });
}
