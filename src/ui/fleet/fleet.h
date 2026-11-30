#pragma once

#include <QWidget>
#include "DashboardService.h"

class QWebEngineView;

QT_BEGIN_NAMESPACE
namespace Ui {
class FleetWidget;
}
QT_END_NAMESPACE

namespace carent::ui {

class FleetWidget : public QWidget {
    Q_OBJECT

public:
    explicit FleetWidget(DashboardService *service ,QWidget *parent = nullptr);
    ~FleetWidget() override;

private:
   Ui::FleetWidget *ui;
};

} // namespace carent::ui