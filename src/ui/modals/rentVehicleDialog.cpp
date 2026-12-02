#include "rentVehicleDialog.h"
#include "ui_rentVehicleDialog.h"

#include <QMessageBox>
#include <DashboardService.h>

namespace carent::ui{

    RentVehicleDialog::RentVehicleDialog(DashboardService *service, QWidget* parent): QDialog(parent), ui(new Ui::RentVehicleDialog) {
        ui->setupUi(this);

        const auto vehicles = service->getVehicles();
        const auto customers = service->getCustomers();

        for (int row = 0; row < vehicles.size(); ++row){
            const auto &v = vehicles[row];
            if(v->status() != Vehicle::Status::Incident && v->status() != Vehicle::Status::InService && v->status() != Vehicle::Status::Rented){
                qDebug() << v->brand();
                QString vehicleLabel = v->brand() + " " + v->model() + " " + v->plate();

                ui->comboVehicle->addItem(vehicleLabel, v->id());
            }   
        }
        for(int row = 0; row < customers.size();++row){
            const auto &customer = customers[row];

            if(customer.status() != Customer::CustomerStatus::CannotRent){
                QString customerLabel = customer.name() + " " + customer.surname() + " " + customer.licence();

                ui->comboDriver->addItem(customerLabel, customer.id());
            }
        }
    }

    RentVehicleDialog::~RentVehicleDialog() {
        delete ui;
    }
    void RentVehicleDialog::onRentClicked(){

    }
}