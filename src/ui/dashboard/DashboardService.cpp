#include "DashboardService.h"
#include "../database/DatabaseManager.h"
#include <QDate>
#include <QHash>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <algorithm>

DashboardService::DashboardService(QObject *parent) : QObject(parent) {}

DashboardData DashboardService::loadDashboardData() const {
    DashboardData result;

    auto &db = DatabaseManager::instance();

    const auto vehicles = db.getAllVehicles();
    const auto customers = db.getAllCustomers();
    const auto rentals = db.getAllRentals();
    const auto notifications = db.getAllNotifications();

    QHash<int, QSharedPointer<Vehicle>> vehicleById;
    for(const auto &v : vehicles){
        vehicleById.insert(v->id(), v);

        switch(v->status()){
            case Vehicle::Status::Available:
                result.availableCount++;
                break;
            case Vehicle::Status::Rented:
                result.rentedCount++;
                break;
            default:
                result.serviceCount++;
                break;
        }
    }

    QHash<int, Customer> customerById;
    QHash<int, QString> activePlateByCustomer;

    for (const auto &c : customers) {
        customerById.insert(c.id(), c);
    }

    for (Notification notification : notifications) {
        QString entityDetails;
        const int entityId = notification.entity_id();

        switch (notification.entity()) {
        case Notification::Entity::VEHICLE: {
            const auto vehicle = vehicleById.value(entityId);
            entityDetails = vehicle
                ? QString("%1 %2 • %3").arg(vehicle->brand(), vehicle->model(), vehicle->plate())
                : QString("Pojazd #%1").arg(entityId);
            break;
        }
        case Notification::Entity::CUSTOMER: {
            const auto customerIt = customerById.constFind(entityId);
            entityDetails = customerIt != customerById.cend()
                ? QString("%1 %2").arg(customerIt->name(), customerIt->surname())
                : QString("Klient #%1").arg(entityId);
            break;
        }
        case Notification::Entity::RENTAL: {
            const auto rentalIt = std::find_if(rentals.cbegin(), rentals.cend(),
                [entityId](const Rental &rental) { return rental.id() == entityId; });
            if (rentalIt == rentals.cend()) {
                entityDetails = QString("Wynajem #%1").arg(entityId);
                break;
            }

            QStringList relatedEntities;
            const auto vehicle = vehicleById.value(rentalIt->vehicleId());
            if (vehicle) {
                relatedEntities.append(
                    QString("%1 %2 • %3").arg(vehicle->brand(), vehicle->model(), vehicle->plate()));
            }
            const auto customerIt = customerById.constFind(rentalIt->customerId());
            if (customerIt != customerById.cend()) {
                relatedEntities.append(QString("%1 %2").arg(customerIt->name(), customerIt->surname()));
            }
            entityDetails = relatedEntities.isEmpty()
                ? QString("Wynajem #%1").arg(entityId)
                : relatedEntities.join(" — ");
            break;
        }
        }

        result.notifications.append({
            notification.id(),
            notification.title(),
            notification.message(),
            notification.type(),
            notification.is_read(),
            entityDetails,
            notification.created_at()
        });
    }

    const QDate today = QDate::currentDate();

    for(const auto &r : rentals){
        if(r.status() != Rental::Status::Active) continue;

        auto v = vehicleById.value(r.vehicleId());
        qDebug()<<"ID w DashboardService: "<<r.vehicleId();
        if(!v || !customerById.contains(r.customerId())) continue;

        const Customer &c = customerById[r.customerId()];
        activePlateByCustomer.insert(c.id(), v->plate());
        
        DashboardRentalRow row;

        row.carName = v->brand() + " " + v->model();
        row.clientName = c.name() + " " + c.surname().left(1) + ".";
        row.plate = v->plate();
        row.daysLeft = qMax(0, static_cast<int>(today.daysTo(r.endDate())));

        result.rentals.append(row);
    }

    for (const auto &c : customers) {
        DashboardClientRow row;
        row.fullName = c.name() + " " + c.surname();
        row.activePlate = activePlateByCustomer.value(c.id(), "Brak");
        row.hasValidLicence = !c.licence().isEmpty();
        row.isActive = (c.status() == Customer::CustomerStatus::CanRent);

        result.clients.append(row);
    }

    return result;

}
QList<QSharedPointer<Vehicle>> DashboardService::getVehicles() const {
    return DatabaseManager::instance().getAllVehicles();
}

QList<Customer> DashboardService::getCustomers() const {
    return DatabaseManager::instance().getAllCustomers();
}

QList<Rental> DashboardService::getRentals() const {
    return DatabaseManager::instance().getAllRentals();
}
QList<Notification> DashboardService::getNotifications() const{
    return DatabaseManager::instance().getAllNotifications();
}

bool DashboardService::markNotificationAsRead(int notificationId) {
    QSqlQuery query;
    query.prepare("UPDATE notifications SET is_read = 1 WHERE id = :id");
    query.bindValue(":id", notificationId);

    if(DatabaseManager::instance().executeCustomQuery(query)){
        QMetaObject::invokeMethod(this, [this]() { emit dataChanged(); }, Qt::QueuedConnection);
        return true;
    }
    return false;
}

bool DashboardService::addVehicle(QSharedPointer<Vehicle> vehicle) {
    if (DatabaseManager::instance().addVehicle(vehicle)) {
        emit dataChanged(); // Automatycznie odświeży Flotę I wykres kołowy na Dashboardzie!
        return true;
    }
    return false;
}

bool DashboardService::addCustomer(Customer &customer) {
    if (DatabaseManager::instance().addCustomer(customer)) {
        emit dataChanged();
        return true;
    }
    return false;
}

bool DashboardService::addRental(Rental &rental) {
    if (DatabaseManager::instance().addRental(rental)) {
        emit dataChanged();
        return true;
    }
    return false;
}
bool DashboardService::deleteVehicle(QSharedPointer<Vehicle> vehicle){
    if(DatabaseManager::instance().removeVehicle(vehicle->id())){
        emit dataChanged();
        return true;
    }
    return false;
}