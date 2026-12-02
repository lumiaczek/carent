#include "addVehicleDialog.h"
#include "ui_addVehicleDialog.h"
#include "vehicles/PassengerCar.h"
#include "vehicles/DeliveryVan.h"

#include <QMessageBox>

namespace carent::ui {

AddVehicleDialog::AddVehicleDialog(QWidget *parent)
    : QDialog(parent), ui(new Ui::AddVehicleDialog) {
    ui->setupUi(this);

    ui->spinYear->setRange(1920, QDate::currentDate().year());

    // Typ pojazdu (0 = PassengerCar, 1 = DeliveryVan)
    ui->comboVehicleType->addItem("Samochód osobowy", static_cast<int>(Vehicle::Type::PassengerCar));
    ui->comboVehicleType->addItem("Samochód dostawczy", static_cast<int>(Vehicle::Type::DeliveryVan));

    // Kategoria z Twojego enum class Category
    ui->comboCategory->addItem("Economy", static_cast<int>(Vehicle::Category::Economy));
    ui->comboCategory->addItem("Premium", static_cast<int>(Vehicle::Category::Premium));

    // Nadwozie - widoczne tylko na stronie 0 (PassengerCar)
    ui->comboBodyClass->addItem("SUV", static_cast<int>(PassengerCar::BodyClass::SUV));
    ui->comboBodyClass->addItem("Coupe", static_cast<int>(PassengerCar::BodyClass::Coupe));
    ui->comboBodyClass->addItem("Sedan", static_cast<int>(PassengerCar::BodyClass::Sedan));
    ui->comboBodyClass->addItem("Hatchback", static_cast<int>(PassengerCar::BodyClass::Hatchback));
    ui->comboBodyClass->addItem("Roadster", static_cast<int>(PassengerCar::BodyClass::Roadster));

    // Paliwo z Twojego enum class Fuel
    ui->comboFuel->addItem("Benzyna (Gas)", static_cast<int>(Vehicle::Fuel::Gas));
    ui->comboFuel->addItem("Diesel", static_cast<int>(Vehicle::Fuel::Diesel));
    ui->comboFuel->addItem("LPG", static_cast<int>(Vehicle::Fuel::LPG));
    ui->comboFuel->addItem("Elektryczny", static_cast<int>(Vehicle::Fuel::Electric));

    // Skrzynia biegów z Twojego enum class Transmission
    ui->comboTransmission->addItem("Manualna", static_cast<int>(Vehicle::Transmission::Manual));
    ui->comboTransmission->addItem("Automatyczna", static_cast<int>(Vehicle::Transmission::Automatic));

    // Przełączanie dolnej sekcji pól (0 = pageCar z BodyClass, 1 = pageVan bez BodyClass)
    connect(ui->comboVehicleType, &QComboBox::currentIndexChanged,
            ui->stackedSpecs, &QStackedWidget::setCurrentIndex);

    connect(ui->btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(ui->btnSave, &QPushButton::clicked, this, &AddVehicleDialog::onSaveClicked);
}

AddVehicleDialog::~AddVehicleDialog() {
    delete ui;
}

void AddVehicleDialog::onSaveClicked() {
    if (ui->editBrand->text().trimmed().isEmpty() ||
        ui->editModel->text().trimmed().isEmpty() ||
        ui->editPlate->text().trimmed().isEmpty() ) {
        QMessageBox::warning(this, "Brakujące dane", "Uzupełnij markę, model oraz numer rejestracyjny.");
        return;
    }
    accept();
}

QSharedPointer<Vehicle> AddVehicleDialog::createVehicle() const {
    const QString brand = ui->editBrand->text().trimmed();
    const QString model = ui->editModel->text().trimmed();
    const QString plate = ui->editPlate->text().trimmed().toUpper();
    const int year = ui->spinYear->value();
    const auto category = static_cast<Vehicle::Category>(ui->comboCategory->currentData().toInt());
    const double rate = ui->spinDailyRate->value();
    const auto status = Vehicle::Status::Available;
    const auto trans = static_cast<Vehicle::Transmission>(ui->comboTransmission->currentData().toInt());
    const auto fuel = static_cast<Vehicle::Fuel>(ui->comboFuel->currentData().toInt());
    const int mileage = ui->spinMileage->value();

    if (ui->comboVehicleType->currentIndex() == 0) {
        const auto bodyClass = static_cast<PassengerCar::BodyClass>(ui->comboBodyClass->currentData().toInt());
        return QSharedPointer<PassengerCar>::create(
            0,
            brand,
            model,
            plate,
            year,
            category,
            rate,
            status,
            ui->spinSeats->value(),
            ui->spinDoors->value(),
            ui->chkIsofix->isChecked(),
            trans,
            fuel,
            bodyClass,
            mileage
        );
    } else {
        return QSharedPointer<DeliveryVan>::create(
            0,
            brand,
            model,
            plate,
            year,
            category,
            rate,
            status,
            trans,
            fuel,
            mileage,
            ui->spinCapacity->value(),
            ui->spinVolume->value(),
            ui->chkTailLift->isChecked(),
            ui->spinHeight->value()
        );
    }
}

} // namespace carent::ui