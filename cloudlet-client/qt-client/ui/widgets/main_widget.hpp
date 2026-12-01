//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_MAIN_WIDGET_HPP
#define CLOUDLET_MAIN_WIDGET_HPP
#include <QWidget>
#include <QLabel>
#include <QProgressBar>

#include "cloudlet-client/core/gateways/i_packages_queue_gateway.hpp"
#include "cloudlet-client/core/usecases/send_file.hpp"
#include <QVBoxLayout>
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
    MainWidget(std::string login, std::uint32_t id, bool admin, std::uintmax_t size, std::uintmax_t used_size, SendFileUC& send_file_uc, QWidget* parent);
private:
    QLabel* login_label_;
    QLabel* id_label_;
    QProgressBar* capacity_progress_bar_;
    SendFileUC& send_file_uc_;
    QVBoxLayout* container_files_;
    std::string current_path_;
    std::uintmax_t global_size_;
    std::uintmax_t used_size_;

    void refresh_progress_bar();
};


#endif //CLOUDLET_MAIN_WIDGET_HPP
