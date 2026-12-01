#pragma once

#include <QWidget>
#include <QList>
#include <QSharedPointer>
#include "DashboardService.h"
#include "../core/vehicles/Vehicle.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class FleetWidget;
}
QT_END_NAMESPACE

namespace carent::ui {

class FleetWidget : public QWidget {
    Q_OBJECT

public:
    explicit FleetWidget(DashboardService *service, QWidget *parent = nullptr);
    ~FleetWidget() override;

private:
    void reloadFromDb();
    void renderTable();
    QWidget *createStatusPill(Vehicle::Status status);
    QWidget *createActionButtons(const QSharedPointer<Vehicle> &vehicle);

    Ui::FleetWidget *ui;
    DashboardService *m_service;
    QList<QSharedPointer<Vehicle>> m_vehicles;
};

} // namespace carent::ui