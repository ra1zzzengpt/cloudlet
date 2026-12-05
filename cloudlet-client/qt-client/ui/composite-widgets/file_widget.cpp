#include <cloudlet-client/qt-client/ui/composite-widgets/file_widget.hpp>

#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QMouseEvent>

#include <cloudlet-client/core/utils/unit_scaling.hpp>
#include <cloudlet-client/qt-client/ui/dialogs/file_dialog.hpp>

FileWidget::FileWidget(std::string name, std::uintmax_t size, LoadFileUC& load_file_uc, std::function<AddedWidget(std::string filename, std::uintmax_t size)> add_download_callback, QWidget *parent) : QWidget(parent), load_file_uc_(load_file_uc), name_(name.c_str()), size_(size), add_download_callback_(add_download_callback)
{
    m_root_layout = new QHBoxLayout(this);

    m_name_label = new QLabel(name_.c_str(),this);

    m_size_label= new QLabel(unit_scaling(size_).to_string().c_str(),this);

    m_root_layout->addWidget(m_name_label);
    m_root_layout->addStretch();
    m_root_layout->addWidget(m_size_label);
}

void FileWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        FileDialog* dialog = new FileDialog(name_,size_,load_file_uc_, add_download_callback_, this);
        dialog->exec();
        event->accept();
    }
    QWidget::mousePressEvent(event);
}
