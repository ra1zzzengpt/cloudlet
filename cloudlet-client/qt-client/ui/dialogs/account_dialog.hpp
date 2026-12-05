//
// Created by arch on 12/18/26.
//

#ifndef CLOUDLET_ACCOUNT_DIALOG_HPP
#define CLOUDLET_ACCOUNT_DIALOG_HPP

#include <QDialog>
#include <QVBoxLayout>
#include <QLabel>

#include <cloudlet-client/qt-client/ui/widgets/progress_widget.hpp>

class AccountDialog : public QDialog
{
    Q_OBJECT

public:
    AccountDialog(std::uint32_t id, std::string login, std::uintmax_t capacity, std::uintmax_t used_size, QWidget* parent);

private:
    QVBoxLayout* m_root_layout;

    QLabel* m_login_label;
    QLabel* m_id_label;

    ProgressWidget* m_progress_widget;

    std::uint32_t id_;
    std::string login_;
    std::uintmax_t capacity_;
    std::uintmax_t used_size_;
};


#endif //CLOUDLET_ACCOUNT_DIALOG_HPP
