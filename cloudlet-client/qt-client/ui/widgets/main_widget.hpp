//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_MAIN_WIDGET_HPP
#define CLOUDLET_MAIN_WIDGET_HPP
#include <QWidget>
#include <QLabel>
#include <QProgressBar>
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
    MainWidget(std::string login, std::uint32_t id, bool admin, QWidget* parent);
    QLabel* login_label_;
    QLabel* id_label_;
    QProgressBar* capacity_progress_bar_;
};


#endif //CLOUDLET_MAIN_WIDGET_HPP
