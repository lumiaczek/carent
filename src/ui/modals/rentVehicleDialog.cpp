#include "rentVehicleDialog.h"
#include "ui_rentVehicleDialog.h"

#include <QMessageBox>
#include <DashboardService.h>

namespace carent::ui{

    void RentVehicleDialog::recalculateTotalCost(){
        double dailyRate = ui->comboVehicle->currentData(Qt::UserRole + 1).toDouble();
        qDebug() << "daily rate: " << dailyRate;

        qint64 seconds = ui->dateStart->dateTime().secsTo(ui->dateEnd->dateTime());
        int days = qMax(1, static_cast<int>(std::ceil(seconds / 86400.0)));
        m_calculatedTotal = days * dailyRate;
        qDebug() << "total: " << m_calculatedTotal;

        ui->lblTotalCost->setText(
            QString("Czas najmu: %1 dni   •   Koszt całkowity: %2 zł").arg(days).arg(m_calculatedTotal)
        );
    }

    RentVehicleDialog::RentVehicleDialog(DashboardService *service, QWidget* parent): QDialog(parent), ui(new Ui::RentVehicleDialog) {
        ui->setupUi(this);
        QDateTime now = QDateTime::currentDateTime();
        ui->dateStart->setMinimumDateTime(now);
        ui->dateStart->setDateTime(now);

        ui->dateEnd->setMinimumDateTime(now.addDays(1));
        ui->dateEnd->setDateTime(now.addDays(1));

        connect(ui->dateStart, &QDateTimeEdit::dateTimeChanged, this, [this](const QDateTime &start) {
        ui->dateEnd->setMinimumDateTime(start.addDays(1));
            recalculateTotalCost();
        });

        // 2. Zmiana daty zwrotu -> przelicz cenę
        connect(ui->dateEnd, &QDateTimeEdit::dateTimeChanged, this, [this]() {
            recalculateTotalCost();
        });

        // 3. Zmiana wybranego auta w ComboBox -> przelicz cenę dla nowej stawki dobowej
        connect(ui->comboVehicle, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
            recalculateTotalCost();
        });

        connect(ui->btnCancel, &QPushButton::clicked, this, &QDialog::reject);
        connect(ui->btnSave, &QPushButton::clicked, this, &RentVehicleDialog::onSaveClicked);

        const auto vehicles = service->getVehicles();
        const auto customers = service->getCustomers();

        int addedToComboBox = 0;
        for (int row = 0; row < vehicles.size(); ++row){
            const auto &v = vehicles[row];
            if(v->status() != Vehicle::Status::Incident && v->status() != Vehicle::Status::InService && v->status() != Vehicle::Status::Rented){
                qDebug() << v->brand();
                QString vehicleLabel = v->brand() + " " + v->model() + " " + v->plate();

                ui->comboVehicle->addItem(vehicleLabel, v->id());
                ui->comboVehicle->setItemData(addedToComboBox, v->dailyRate(), Qt::UserRole + 1);
                addedToComboBox++;
            }   
        }
        for(int row = 0; row < customers.size();++row){
            const auto &customer = customers[row];

            if(customer.status() != Customer::CustomerStatus::CannotRent){
                QString customerLabel = customer.name() + " " + customer.surname() + " " + customer.licence();

                ui->comboDriver->addItem(customerLabel, customer.id());
            }
        }
        recalculateTotalCost();
    }

    RentVehicleDialog::~RentVehicleDialog() {
        delete ui;
    }

    void RentVehicleDialog::onSaveClicked() {
        qDebug() << "onSaveClicked wywołane!";
        if (ui->comboVehicle->currentIndex() < 0 || !ui->comboVehicle->currentData().isValid()) {
            QMessageBox::warning(this, "Brak pojazdu", "Wybierz dostępny pojazd z listy.");
            return;
        }

        if (ui->comboDriver->currentIndex() < 0 || !ui->comboDriver->currentData().isValid()) {
            QMessageBox::warning(this, "Brak klienta", "Wybierz klienta z listy.");
            return;
        }

        const QDateTime startDt = ui->dateStart->dateTime();
        const QDateTime endDt = ui->dateEnd->dateTime();

        if (!startDt.isValid() || !endDt.isValid() || startDt.secsTo(endDt) < 86400) {
            QMessageBox::warning(this, "Nieprawidłowy okres najmu",
                                "Minimalny czas wynajmu to 1 dzień (24 godziny).");
            return;
        }

        if (m_calculatedTotal <= 0.0) {
            QMessageBox::warning(this, "Błąd kalkulacji", "Koszt wynajmu musi być większy od 0 zł.");
            return;
        }

        accept();
    }

    Rental RentVehicleDialog::createRental() const {
        int vehicleId = ui->comboVehicle->currentData().toInt();
        int customerId = ui->comboDriver->currentData().toInt();
        QDate startDate = ui->dateStart->dateTime().date();
        QDate endDate = ui->dateEnd->dateTime().date();

        return Rental(0, customerId, vehicleId, startDate, endDate,
                    m_calculatedTotal, Rental::Status::Active);
    }
}