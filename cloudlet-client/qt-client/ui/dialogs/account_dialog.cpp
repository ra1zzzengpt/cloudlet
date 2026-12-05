#include <cloudlet-client/qt-client/ui/dialogs/account_dialog.hpp>

AccountDialog::AccountDialog(std::uint32_t id, std::string login, std::uintmax_t capacity, std::uintmax_t used_size, QWidget *parent)
    :
QDialog(parent),
id_(id),
login_(login),
capacity_(capacity),
used_size_(used_size)
{
    this->setMinimumSize(800,200);
    m_root_layout = new QVBoxLayout(this);

    m_login_label = new QLabel(std::format("Login: {}", login).c_str(), this);
    m_id_label = new QLabel(std::format("ID: {}", std::to_string(id)).c_str(), this);
    m_progress_widget = new ProgressWidget("Cloudlet capacity: ",capacity_,this);
    m_progress_widget->updateUsedCapacity(used_size_);

    m_root_layout->addWidget(m_login_label);
    m_root_layout->addWidget(m_id_label);
    m_root_layout->addWidget(m_progress_widget);
}
