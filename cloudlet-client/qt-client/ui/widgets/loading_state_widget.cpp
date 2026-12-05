#include <cloudlet-client/qt-client/ui/widgets/loading_state_widget.hpp>

#include <iostream>
#include <QLabel>
#include <QScrollArea>

LoadingStateWidget::LoadingStateWidget(QWidget *parent) : QWidget(parent)
{
    m_root_layout = new QVBoxLayout(this);

    m_downloading_label = new QLabel("Downloading: ", this);

    m_downloading_widget = new QWidget();
    m_downloading_widget_layout = new QVBoxLayout(m_downloading_widget);
    m_downloading_widget_layout->setAlignment(Qt::AlignTop);
    m_downloading_widget_layout->setSpacing(5);
    m_downloading_widget_layout->addStretch();

    m_downloading_scroll_area = new QScrollArea(this);
    m_downloading_scroll_area->setWidgetResizable(true);
    m_downloading_scroll_area->setWidget(m_downloading_widget);

    m_loading_label = new QLabel("Loading: ", this);

    m_loading_widget = new QWidget();
    m_loading_widget_layout = new QVBoxLayout(m_loading_widget);
    m_loading_widget_layout->setAlignment(Qt::AlignTop);
    m_loading_widget_layout->setSpacing(5);
    m_loading_widget_layout->addStretch();

    m_loading_scroll_area = new QScrollArea(this);
    m_loading_scroll_area->setWidgetResizable(true);
    m_loading_scroll_area->setWidget(m_loading_widget);

    m_root_layout->addWidget(m_downloading_label);
    m_root_layout->addWidget(m_downloading_scroll_area);
    m_root_layout->addWidget(m_loading_label);
    m_root_layout->addWidget(m_loading_scroll_area);
}

void LoadingStateWidget::checkState()
{
    set_download_visibility(m_downloading_widget_layout->count() > 1);
    set_load_visibility(m_loading_widget_layout->count() > 1);
}


AddedWidget LoadingStateWidget::addDownloading(std::string filename, std::uintmax_t size)
{
    return addToLayout(filename,size,m_downloading_scroll_area,m_downloading_widget_layout);
}

AddedWidget LoadingStateWidget::addLoading(std::string filename, std::uintmax_t size)
{
    return addToLayout(filename,size, m_loading_scroll_area, m_loading_widget_layout);
}

AddedWidget LoadingStateWidget::addToLayout(std::string filename, std::uintmax_t size, QWidget* parent_scroll_area, QVBoxLayout* parent_layout)
{
    ProgressWidget* progress_widget = new ProgressWidget(filename,size,parent_scroll_area);
    parent_layout->insertWidget(parent_layout->count() - 1, progress_widget);
    std::function<void(std::uintmax_t)> callback = [progress_widget](std::uintmax_t size)
    {
        QMetaObject::invokeMethod(progress_widget, [progress_widget, size]()
        {
            progress_widget->updateUsedCapacity(size);
        });
    };
    std::function<void()> check_state_callback = [this]()->void
    {
        QMetaObject::invokeMethod(this, [this]->void
        {
            this->checkState();
        });
    };
    return AddedWidget{.widget = progress_widget, .callback = callback, .check_state_callback = check_state_callback};
}

void LoadingStateWidget::set_load_visibility(bool visibility)
{
    m_loading_label->setVisible(visibility);
    m_loading_scroll_area->setVisible(visibility);
    m_loading_widget->setVisible(visibility);
}

void LoadingStateWidget::set_download_visibility(bool visibility)
{
    m_downloading_label->setVisible(visibility);
    m_downloading_scroll_area->setVisible(visibility);
    m_downloading_widget->setVisible(visibility);
}
