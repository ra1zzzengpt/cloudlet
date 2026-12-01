#include "file_dialog.hpp"

#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>

// todo add more info
FileDialog::FileDialog(QString filename, QString size, QWidget *parent) : QDialog(parent)
{
    this->setFixedSize(QSize(300,600));
    QVBoxLayout* root = new QVBoxLayout(this);

    QHBoxLayout* top_layout = new QHBoxLayout();
    top_layout->addStretch();
    QPushButton* exit = new QPushButton("X",this);
    top_layout->addWidget(exit);

    QLabel* name = new QLabel(filename,this);
    QLabel* size_l = new QLabel(size,this);

    root->addLayout(top_layout);
    root->addWidget(name);
    root->addWidget(size_l);

    connect(exit, &QPushButton::clicked, [this]->void
    {
        this->deleteLater();
    });
}
