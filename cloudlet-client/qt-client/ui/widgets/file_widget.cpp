#include "file_widget.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QMouseEvent>

#include "ui/dialogs/file_dialog.hpp"

FileWidget::FileWidget(std::string name, std::uintmax_t size, QWidget *parent) : QWidget(parent), name_(name.c_str()), size_(std::to_string(size).c_str())
{
    QHBoxLayout* root_layout = new QHBoxLayout(this);

    QLabel* name_label = new QLabel(name_,this);

    QLabel* size_label= new QLabel(size_,this);

    root_layout->addWidget(name_label);
    root_layout->addStretch();
    root_layout->addWidget(size_label);
}

void FileWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        FileDialog* dialog = new FileDialog(name_,size_,this);
        dialog->show();
        event->accept();
    }
    QWidget::mousePressEvent(event);
}
