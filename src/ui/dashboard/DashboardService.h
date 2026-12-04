#pragma once
#include <QObject>
#include "DashboardModels.h"
#include <vehicles/Vehicle.h>
#include "Customer.h"
#include "Rental.h"
#include "Notification.h"

class DashboardService : public QObject {
    Q_OBJECT
public:
    explicit DashboardService(QObject *parent = nullptr);

    DashboardData loadDashboardData() const;

    QList<QSharedPointer<Vehicle>> getVehicles() const;
    QList<Customer> getCustomers() const;
    QList<Rental> getRentals() const;
    QList<Notification> getNotifications() const;

    bool addVehicle(QSharedPointer<Vehicle> vehicle);
    bool addCustomer(Customer &customer);
    bool addRental(Rental &rental);
    bool deleteVehicle(QSharedPointer<Vehicle> vehicle);
    bool markNotificationAsRead(int notificationId);

signals:
    void dataChanged();
};