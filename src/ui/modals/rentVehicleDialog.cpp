#include "rentVehicleDialog.h"
#include "ui_rentVehicleDialog.h"

#include <QMessageBox>
#include <DashboardService.h>

namespace carent::ui{

    RentVehicleDialog::RentVehicleDialog(DashboardService *service, QWidget* parent): QDialog(parent), ui(new Ui::RentVehicleDialog) {
        ui->setupUi(this);

        QList<QSharedPointer<Vehicle>> vehicles = service->getVehicles();
        QList<Customer> customers = service->getCustomers();

        for (int row = 0; row < vehicles.size(); ++row){
            const auto &v = vehicles[row];
            qDebug() << v->brand();
            QString vehicleLabel = v->brand() + " " + v->model() + " " + v->plate();

            ui->comboVehicle->addItem(vehicleLabel, v->id());
        }
    }

    RentVehicleDialog::~RentVehicleDialog() {
        delete ui;
    }
    void RentVehicleDialog::onRentClicked(){

    }
}