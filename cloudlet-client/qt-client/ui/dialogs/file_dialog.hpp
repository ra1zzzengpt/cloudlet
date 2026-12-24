//
// Created by arch on 12/1/26.
//

#ifndef CLOUDLET_FILE_DIALOG_HPP
#define CLOUDLET_FILE_DIALOG_HPP
#include <QDialog>
#include <QVBoxLayout>
#include <QLabel>

#include <cloudlet-client/core/usecases/load_file.hpp>
#include <cloudlet-client/qt-client/ui/widgets/loading_state_widget.hpp>
#include <cloudlet-client/qt-client/ui/widgets/progress_widget.hpp>

class FileDialog : public QDialog
{
    Q_OBJECT
public:
    explicit FileDialog(std::string filename, std::uintmax_t size, LoadFileUC& load_file_uc,
        std::function<AddedWidget(std::string filename, std::uintmax_t size)> add_download,
        QPixmap& file_pixmap,
        QWidget *parent);

private:
    QWidget* parent_;

    QVBoxLayout* m_root_layout;

    QHBoxLayout* m_top_layout;
    QPushButton* m_exit_button;

    QLabel* m_icon_label;
    QPixmap& file_pixmap_;
    QLabel* m_name;
    QLabel* m_size;
    QPushButton* m_download_button;

    void on_download(Package package);

    std::string filename_;
    std::uintmax_t size_;
    LoadFileUC& load_file_uc_;
    std::function<AddedWidget(std::string filename, std::uintmax_t size)> add_download_;
};


#endif //CLOUDLET_FILE_DIALOG_HPP
