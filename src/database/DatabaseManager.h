#pragma once
#include <QSqlDatabase>
#include <QString>
#include "../core/vehicles/Vehicle.h"
#include "../core/Customer.h"
#include "../core/Rental.h"
#include "../core/Notification.h"

class DatabaseManager{
    public:
        static DatabaseManager& instance();

        bool conn_open(const QString& dbPath = "carent_database.db");
        void close();
        bool initSchema();
        bool addVehicle(QSharedPointer<Vehicle> v);
        bool removeVehicle(int id);
        QList<QSharedPointer<Vehicle>> getAllVehicles();
        bool addCustomer(Customer& customer);
        QList<Customer> getAllCustomers(); 
        bool addRental(Rental& rental);
        QList<Rental> getAllRentals();
        QList<Notification> getAllNotifications();
        bool addNotification(Notification& notification);
        bool executeCustomQuery(QSqlQuery query);

    private:
        DatabaseManager() = default;
        ~DatabaseManager();
        DatabaseManager(const DatabaseManager&) = delete;
        DatabaseManager& operator=(const DatabaseManager&) = delete;
        
        QSqlDatabase db;
};