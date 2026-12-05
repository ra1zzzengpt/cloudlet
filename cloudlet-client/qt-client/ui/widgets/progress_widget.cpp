#include <cloudlet-client/qt-client/ui/widgets/progress_widget.hpp>

#include <QHBoxLayout>

#include "cloudlet-client/core/utils/unit_scaling.hpp"

ProgressWidget::ProgressWidget(std::string label_text, std::uintmax_t capacity, QWidget* parent) : QWidget(parent), capacity_(capacity), label_text_(label_text)
{
    m_root_layout = new QHBoxLayout(this);
    m_root_layout->setContentsMargins(0, 0, 0, 0);

    m_label = new QLabel(label_text_.c_str(),this);

    m_progress_bar = new QProgressBar(this);
    m_progress_bar->setRange(0,100);
    updateValue();

    m_root_layout->addWidget(m_label);
    m_root_layout->addWidget(m_progress_bar);
}

void ProgressWidget::updateUsedCapacity(std::uintmax_t used_capacity)
{
    used_capacity_ = used_capacity;
    updateValue();
}

void ProgressWidget::updateValue()
{
    m_progress_bar->setValue(
                capacity_ == 0 ? 0 : static_cast<int>(static_cast<double>(used_capacity_) * 100.0 / static_cast<double>(capacity_)));
    m_progress_bar->setFormat(
        QString("%1/%2 (%p%)")
        .arg(unit_scaling(used_capacity_).to_string())
        .arg(unit_scaling(capacity_).to_string())
        );
}
