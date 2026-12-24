//
// Created by arch on 11/27/26.
//

#ifndef CLOUDLET_FILE_WIDGET_HPP
#define CLOUDLET_FILE_WIDGET_HPP
#include <QWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <cloudlet-client/core/usecases/load_file.hpp>
#include <cloudlet-client/qt-client/ui/widgets/loading_state_widget.hpp>


class FileWidget : public QWidget
{
    Q_OBJECT
public:
    // todo add file Icon
    FileWidget(std::string name, std::uintmax_t size, LoadFileUC& load_file_uc,
        std::function<AddedWidget(std::string filename, std::uintmax_t size)> add_download_callback,
        QPixmap& file_icon,
        QWidget* parent);
protected:
    void mousePressEvent(QMouseEvent *event) override;
private:
    // MEMBERS
    QHBoxLayout* m_root_layout;
    QLabel* m_icon_label;
    QPixmap& m_file_icon;
    QLabel* m_name_label;
    QLabel* m_size_label;

    // PRIVATE VARIABLES
    std::string name_;
    std::uintmax_t size_;
    LoadFileUC& load_file_uc_;
    std::function<AddedWidget(std::string filename, std::uintmax_t size)> add_download_callback_;
};


#endif //CLOUDLET_FILE_WIDGET_HPP
