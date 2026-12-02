#include "fleet.h"
#include "ui_fleet.h"
#include "../core/vehicles/PassengerCar.h"
#include "../core/vehicles/DeliveryVan.h"
#include "svg_helper.h"
#include "../modals/rentVehicleDialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QTableWidgetItem>
#include "addVehicleDialog.h"
#include <QMessageBox>
#include <QDebug>

namespace carent::ui {

FleetWidget::FleetWidget(DashboardService *service, QWidget *parent)
    : QWidget(parent), ui(new Ui::FleetWidget), m_service(service) {
    ui->setupUi(this);

    ui->btnRent->setIcon(colorizeSvgIcon(":/icons/key-square.svg", Qt::white, {16, 16}));
    ui->btnRent->setIconSize({16, 16});

    ui->btnAdd->setIcon(colorizeSvgIcon(":/icons/circle-plus.svg", Qt::white, {16, 16}));
    ui->btnRent->setIconSize({16, 16});

    auto *table = ui->tableFleet;
    table->verticalHeader()->setVisible(false);
    table->setShowGrid(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setFocusPolicy(Qt::NoFocus);
    table->verticalHeader()->setDefaultSectionSize(48);

    auto *header = table->horizontalHeader();
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setSectionResizeMode(QHeaderView::Stretch);
    header->setSectionResizeMode(6, QHeaderView::Fixed);
    header->setSectionResizeMode(7, QHeaderView::Fixed);
    table->setColumnWidth(6, 120); // Status
    table->setColumnWidth(7, 100); // Opcje

    // Wyśrodkowanie nagłówków dla Statusu i Opcji
    table->horizontalHeaderItem(6)->setTextAlignment(Qt::AlignCenter);
    table->horizontalHeaderItem(7)->setTextAlignment(Qt::AlignCenter);

    // Sygnały odświeżania oraz przycisków z nagłówka karty
    connect(m_service, &DashboardService::dataChanged, this, &FleetWidget::reloadFromDb);


    connect(ui->btnRent, &QPushButton::clicked, this, [this]() {
        RentVehicleDialog rentDialog(m_service, this);

            if(rentDialog.exec() == QDialog::Accepted){
                auto newRental = rentDialog.createRental();

                if(!m_service->addRental(newRental)){
                    QMessageBox::critical(this, "Błąd zapisu", "Nie udało się zapisać danych o wynajmie w bazie danych");
                }
            }
    });

    connect(ui->btnAdd, &QPushButton::clicked, this, [this](){
        AddVehicleDialog dialog(this);

        if(dialog.exec() == QDialog::Accepted){
            auto newVehicle = dialog.createVehicle();
            if(!m_service->addVehicle(newVehicle)){
                QMessageBox::critical(this, "Błąd zapisu", "Nie udało się zapisać pojazdu w bazie danych.");
            }
        }
    });

    reloadFromDb();
}

FleetWidget::~FleetWidget() {
    delete ui;
}

void FleetWidget::reloadFromDb() {
    m_vehicles = m_service->getVehicles();
    renderTable();
}

void FleetWidget::renderTable() {
    auto *table = ui->tableFleet;
    table->setSortingEnabled(false);
    table->clearContents();
    table->setRowCount(m_vehicles.size());

    QFont boldFont;
    boldFont.setBold(true);

    QLocale plLocale(QLocale::Polish, QLocale::Poland);

    for (int row = 0; row < m_vehicles.size(); ++row) {
        const auto &v = m_vehicles[row];

        // 0: Pojazd (pogrubiony + ukryte ID w UserRole)
        auto *nameItem = new QTableWidgetItem(v->brand() + " " + v->model());
        nameItem->setFont(boldFont);
        nameItem->setForeground(QColor("#1e293b"));
        nameItem->setData(Qt::UserRole, v->id());
        table->setItem(row, 0, nameItem);

        // 1: Rejestracja
        table->setItem(row, 1, new QTableWidgetItem(v->plate()));

        // 2: Kategoria (Osobowe / Dostawczy)
        QString typeText = (v->type() == Vehicle::Type::PassengerCar) ? "Osobowy"
                 : (v->type() == Vehicle::Type::DeliveryVan)  ? "Dostawczy" : "Inny";
table->setItem(row, 2, new QTableWidgetItem(typeText));

        table->setItem(row, 3, new QTableWidgetItem(QString::number(v->year())));

        qDebug() << "Year (fleet view): " << v->year();

        // 4: Przebieg sformatowany ze spacją, np. "26 231 km" (dopasuj v->mileage())
        auto *mileageItem = new QTableWidgetItem();
        mileageItem->setData(Qt::EditRole, v->mileage());
        mileageItem->setText(plLocale.toString(v->mileage()) + " km");
        table->setItem(row, 4, mileageItem);

        // 5: Cena / dzień
        auto *rateItem = new QTableWidgetItem();
        rateItem->setData(Qt::EditRole, v->dailyRate());
        rateItem->setText(QString("%1 zł").arg(qRound(v->dailyRate())));
        table->setItem(row, 5, rateItem);

        // 6: Status (pigułka)
        table->setCellWidget(row, 6, createStatusPill(v->status()));

        // 7: Opcje (ikona edycji i usunięcia)
        table->setCellWidget(row, 7, createActionButtons(v));
    }

    table->setSortingEnabled(true);
}

QWidget *FleetWidget::createStatusPill(Vehicle::Status status) {
    auto *container = new QWidget(this);
    auto *layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setAlignment(Qt::AlignCenter);

    QString text = "Wolny";
    QString bg = "#dcfce7";
    QString fg = "#16a34a";

    if (status == Vehicle::Status::Rented) {
        text = "Wynajęty";
        bg = "#e0f2fe";
        fg = "#0284c7";
    } else if (status == Vehicle::Status::InService) {
        text = "Serwis";
        bg = "#fef3c7";
        fg = "#d97706";
    } else if (status == Vehicle::Status::Incident) {
        text = "Szkoda";
        bg = "#ffe4e6";
        fg = "#e11d48";
    }

    auto *pill = new QLabel(text, container);
    pill->setFixedWidth(92);
pill->setAlignment(Qt::AlignCenter);
pill->setStyleSheet(QString("background-color: %1; color: %2; border-radius: 6px; "
                            "padding: 4px 0px; font-weight: 600; font-size: 12px;")
                        .arg(bg, fg));
    layout->addWidget(pill);
    return container;
}

QWidget *FleetWidget::createActionButtons(const QSharedPointer<Vehicle> &vehicle) {
    auto *container = new QWidget(this);
    auto *layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);
    layout->setAlignment(Qt::AlignCenter);

    auto *btnEdit = new QPushButton(container);
    btnEdit->setFixedSize(28, 28);
    btnEdit->setCursor(Qt::PointingHandCursor);
    btnEdit->setIcon(colorizeSvgIcon(":/icons/square-pen.svg", QColor("#0284c7"), {15, 15}));
    btnEdit->setIconSize(QSize(15, 15));
    btnEdit->setToolTip("Edytuj pojazd");
    btnEdit->setStyleSheet(
        "QPushButton { background-color: #e0f2fe; border: none; border-radius: 6px; padding: 0px; }"
        "QPushButton:hover { background-color: #bae6fd; }"
    );

    auto *btnDelete = new QPushButton(container);
    btnDelete->setFixedSize(28, 28);
    btnDelete->setCursor(Qt::PointingHandCursor);
    btnDelete->setIcon(colorizeSvgIcon(":/icons/trash.svg", QColor("#e11d48"), {15, 15}));
    btnDelete->setIconSize(QSize(15, 15));
    btnDelete->setToolTip("Usuń pojazd");
    btnDelete->setStyleSheet(
        "QPushButton { background-color: #ffe4e6; border: none; border-radius: 6px; padding: 0px; }"
        "QPushButton:hover { background-color: #fecdd3; }"
    );

    connect(btnEdit, &QPushButton::clicked, this, [this, vehicle]() {
        // Otwarcie modala edycji dla 'vehicle'
    });

    connect(btnDelete, &QPushButton::clicked, this, [this, vehicle]() {
        if(vehicle->status() == Vehicle::Status::Rented || vehicle->status() == Vehicle::Status::Incident || vehicle->status() == Vehicle::Status::InService){
            QMessageBox::warning(this, "Ostrzeżenie", "Nie można usunąć pojazdu który jest obecnie wypożyczony lub w serwisie");
            return;
        }
        QString plate = vehicle->plate();
        if(!m_service->deleteVehicle(vehicle)){
            QMessageBox::critical(this, "Błąd", "Nie udało się usunąć pojazdu z bazy danych.");
        }
        else{
            QMessageBox::information(this, "Sukces", "Poprawnie usunięto pojazd " + plate + " z bazy danych.");
        }
    });

    layout->addWidget(btnEdit);
    layout->addWidget(btnDelete);
    return container;
}

} // namespace carent::ui