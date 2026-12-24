//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_MAIN_WIDGET_HPP
#define CLOUDLET_MAIN_WIDGET_HPP
#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>

#include <cloudlet-client/core/gateways/i_packages_queue_gateway.hpp>
#include <cloudlet-client/core/usecases/send_file.hpp>
#include <QVBoxLayout>

#include <cloudlet-client/core/usecases/load_file.hpp>
#include <cloudlet-client/core/domain/file_info.hpp>

#include <cloudlet-client/qt-client/ui/widgets/loading_state_widget.hpp>
#include <cloudlet-client/qt-client/ui/widgets/progress_widget.hpp>
// ------ CLOUD INFO --------
// ==========================
// -- ----- ----  -- | ----- |
// -- ----- ----  -- | ----- |
// -- SCROLL AREA -- | ME NU |
// -- ----- ----  -- | ----- |
// -- ----- ----  -- | ----- |
class MainWidget : public QWidget
{
    Q_OBJECT
public:
    MainWidget(std::string login, std::uint32_t id, bool admin, std::uintmax_t size, std::uintmax_t used_size, std::vector<FileInfo> file_infos, SendFileUC& send_file_uc, LoadFileUC& load_file_uc, QWidget* parent);
private:
    QVBoxLayout* m_root_layout;

    // TOP
    QHBoxLayout* m_top_layout;
    ProgressWidget* m_capacity_progress_bar;
    QPushButton* m_account_button;

    QSplitter* m_splitter;

    // LEFT
    QWidget* m_container;
    QVBoxLayout* m_container_files;
    QScrollArea* m_scroll_area;

    // RIGHT
    QWidget* m_menu_widget;
    QVBoxLayout* m_menu_layout;
    QLabel* m_current_file;
    QPushButton* m_select_file;
    QPushButton* m_upload_file;

    void on_upload(Package package);

    // LOW RIGHT
    LoadingStateWidget* m_loading_state_widget;

    // PRIVATE VARIABLES
    SendFileUC& send_file_uc_;
    LoadFileUC& load_file_uc_;
    std::uint32_t id_;
    std::string login_;
    std::string current_path_;
    std::uintmax_t capacity_;
    std::uintmax_t used_size_;
    std::vector<FileInfo> file_infos_;
    QPixmap file_pixmap_{":/icons/file.png"};
    QIcon user_icon_{":/icons/user.png"};
    QIcon select_icon_{":/icons/select.png"};
    QIcon upload_icon_{":/icons/arrow_up.png"};

    void add_new_files();
};


#endif //CLOUDLET_MAIN_WIDGET_HPP
