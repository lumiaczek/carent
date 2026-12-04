#pragma once
#include <QString>
#include <QList>
#include <QDateTime>
#include "Notification.h"

struct DashboardRentalRow
{
    QString carName;
    QString clientName;
    QString plate;
    int daysLeft = 0;
};

struct DashboardClientRow{
    QString fullName;
    QString activePlate;
    bool hasValidLicence;
    bool isActive;
};

struct DashboardNotificationRow {
    int id = 0;
    QString title;
    QString message;
    Notification::NotificationType type = Notification::NotificationType::NEW_RENTAL;
    bool isRead = false;
    QString entityDetails;
    QDateTime createdAt;
};

struct DashboardData
{
    QList<DashboardClientRow> clients;
    QList<DashboardRentalRow> rentals;
    QList<DashboardNotificationRow> notifications;

    int availableCount = 0;
    int rentedCount = 0;
    int serviceCount = 0;

    int totalVehicles() const {
        return availableCount + rentedCount + serviceCount;
    }
};
