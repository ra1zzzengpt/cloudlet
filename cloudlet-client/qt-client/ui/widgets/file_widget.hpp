//
// Created by arch on 11/27/26.
//

#ifndef CLOUDLET_FILE_WIDGET_HPP
#define CLOUDLET_FILE_WIDGET_HPP
#include <QWidget>


class FileWidget : public QWidget
{
    Q_OBJECT
public:
    // todo add file Icon
    FileWidget(std::string name, std::uintmax_t size, QWidget* parent);
protected:
    void mousePressEvent(QMouseEvent *event) override;
private:
    QString name_;
    QString size_;
};


#endif //CLOUDLET_FILE_WIDGET_HPP
