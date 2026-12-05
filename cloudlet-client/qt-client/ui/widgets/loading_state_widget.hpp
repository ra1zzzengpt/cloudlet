//
// Created by arch on 12/14/26.
//

#ifndef CLOUDLET_LOADING_STATE_WIDGET_HPP
#define CLOUDLET_LOADING_STATE_WIDGET_HPP
#include <QVBoxLayout>
#include <QWidget>
#include <QLabel>
#include <QScrollArea>

#include <cloudlet-client/qt-client/ui/widgets/progress_widget.hpp>

struct AddedWidget
{
    QWidget* widget;
    std::function<void(std::uintmax_t)> callback;
    std::function<void()> check_state_callback;
};

class LoadingStateWidget : public QWidget
{
    Q_OBJECT
public:
    explicit LoadingStateWidget(QWidget* parent);

    AddedWidget addDownloading(std::string filename, std::uintmax_t size);

    AddedWidget addLoading(std::string filename, std::uintmax_t size);

    void checkState();

private:
    void set_download_visibility(bool visibility);
    void set_load_visibility(bool visibility);

    AddedWidget addToLayout(std::string filename, std::uintmax_t size, QWidget* parent_scroll_area, QVBoxLayout* parent_layout);

    QVBoxLayout* m_root_layout;

    QLabel* m_downloading_label;
    QWidget* m_downloading_widget;
    QVBoxLayout* m_downloading_widget_layout;
    QScrollArea* m_downloading_scroll_area;

    QLabel* m_loading_label;
    QWidget* m_loading_widget;
    QVBoxLayout* m_loading_widget_layout;
    QScrollArea* m_loading_scroll_area;
};


#endif //CLOUDLET_LOADING_STATE_WIDGET_HPP
