//
// Created by arch on 12/1/26.
//

#ifndef CLOUDLET_FILE_DIALOG_HPP
#define CLOUDLET_FILE_DIALOG_HPP
#include <QDialog>

class FileDialog : public QDialog
{
    Q_OBJECT
public:
    explicit FileDialog(QString filename, QString size, QWidget *parent);
};


#endif //CLOUDLET_FILE_DIALOG_HPP
