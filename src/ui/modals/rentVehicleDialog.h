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
    Rental createRental() const;
    

private slots:
    void onSaveClicked();

private:
    Ui::RentVehicleDialog *ui;

    void recalculateTotalCost();
    DashboardService *m_service = nullptr;
    double m_calculatedTotal = 0.0;
    
};

} // namespace carent::ui