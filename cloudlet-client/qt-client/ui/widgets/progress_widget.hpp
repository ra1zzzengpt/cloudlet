//
// Created by arch on 12/14/26.
//

#ifndef CLOUDLET_LOADING_WIDGET_HPP
#define CLOUDLET_LOADING_WIDGET_HPP
#include <QWidget>
#include <QHBoxLayout>
#include <QProgressBar>
#include <QLabel>

class ProgressWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ProgressWidget(std::string label_text, std::uintmax_t capacity, QWidget* parent);

    void updateUsedCapacity(std::uintmax_t used_capacity);

private:
    void updateValue();

    std::uintmax_t capacity_;
    std::uintmax_t used_capacity_{0};
    std::string label_text_;

    QHBoxLayout* m_root_layout;
    QLabel* m_label;
    QProgressBar* m_progress_bar;
};


#endif //CLOUDLET_LOADING_WIDGET_HPP
