#pragma once

#include <QDialog>
#include <QSharedPointer>
#include "vehicles/Vehicle.h"
#include <DashboardService.h>

QT_BEGIN_NAMESPACE
namespace Ui { class RentVehicleDialog; }
QT_END_NAMESPACE

namespace carent::ui {

class RentVehicleDialog : public QDialog {
    Q_OBJECT

public:
    explicit RentVehicleDialog(DashboardService *service, QWidget *parent = nullptr);
    ~RentVehicleDialog() override;

    QSharedPointer<Vehicle> rentVehicle() const;

private slots:
    void onRentClicked();

private:
    Ui::RentVehicleDialog *ui;
};

} // namespace carent::ui