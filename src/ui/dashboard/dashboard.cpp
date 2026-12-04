#include "dashboard.h"
#include "../svg_helper.h"
#include "ui_dashboard.h"
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QDate>
#include <QDateTime>
#include <QEvent>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QFont>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>
#include "../modals/rentVehicleDialog.h"
#include <QMessageBox>
#include <functional>
#include <utility>

using namespace carent::ui;

namespace {

class NotificationDoubleClickFilter : public QObject {
public:
    NotificationDoubleClickFilter(QWidget *row, std::function<void()> callback)
        : QObject(row), callback(std::move(callback)) {
        row->installEventFilter(this);
        for (QWidget *child : row->findChildren<QWidget *>()) {
            child->installEventFilter(this);
        }
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        Q_UNUSED(watched);
        if (event->type() != QEvent::MouseButtonDblClick) {
            return false;
        }

        callback();
        return true;
    }

private:
    std::function<void()> callback;
};

QString relativeTimeText(const QDateTime &createdAt) {
    if (!createdAt.isValid()) {
        return {};
    }

    const QDateTime now = QDateTime::currentDateTime();
    const qint64 secondsAgo = createdAt.secsTo(now);
    if (secondsAgo < 0) {
        return "just now";
    }
    if (secondsAgo < 60) {
        return "just now";
    }
    if (secondsAgo < 60 * 60) {
        const qint64 minutes = secondsAgo / 60;
        return QString("%1 min ago").arg(minutes);
    }
    if (secondsAgo < 24 * 60 * 60) {
        const qint64 hours = secondsAgo / (60 * 60);
        return QString("%1 %2 ago").arg(hours).arg(hours == 1 ? "hour" : "hours");
    }

    const qint64 daysAgo = createdAt.date().daysTo(QDate::currentDate());
    return QString("%1 %2 ago").arg(daysAgo).arg(daysAgo == 1 ? "day" : "days");
}

} // namespace

DashboardWindow::DashboardWindow(DashboardService *service, QWidget *parent)
    : QMainWindow(parent), ui(new Ui::DashboardWindow), service(service) {
    ui->setupUi(this);

    setupNavigation();

    QList<QWidget *> cards = {
        ui->cardIncome, ui->cardCosts, ui->cardClientsKpi, ui->cardRentalsKpi,
        ui->cardVehicles, ui->cardRentalsTable, ui->cardNotifications, ui->cardClientsTable};
    for (auto *card : cards) {
        applyShadow(card);
    }

    ui->LogoIcon->setPixmap(colorizeSvgPixmap(":/icons/car-logo.svg", Qt::white, {40, 40}));

    ui->iconIncome->setPixmap(colorizeSvgPixmap(":/icons/trend-up.svg", QColor("#2E9D6E"), {20, 20}));
    ui->iconCosts->setPixmap(colorizeSvgPixmap(":/icons/fuel.svg", QColor("#D64550"), {20, 20}));
    ui->iconClientsKpi->setPixmap(colorizeSvgPixmap(":/icons/user.svg", QColor("#457EAC"), {20, 20}));
    ui->iconRentalsKpi->setPixmap(colorizeSvgPixmap(":/icons/car-front.svg", QColor("#2B95D6"), {20, 20}));

    ui->ActionBtnBlue->setIcon(colorizeSvgIcon(":/icons/key-square.svg", Qt::white, {16, 16}));
    ui->ActionBtnGreen->setIcon(colorizeSvgIcon(":/icons/user-add.svg", Qt::white, {16, 16}));

    setupTable(ui->tableRentals);
    setupTable(ui->tableClients);

    connect(service, &DashboardService::dataChanged, this, &DashboardWindow::populateTables);

    populateTables();
}

DashboardWindow::~DashboardWindow() {
    delete ui;
}

void DashboardWindow::setupNavigation() {
    stack = new QStackedWidget(this);

    auto *dashboardPage = new QWidget(stack);
    auto *dashboardPageLayout = new QVBoxLayout(dashboardPage);
    dashboardPageLayout->setContentsMargins(0, 0, 0, 0);
    dashboardPageLayout->setSpacing(24);

    ui->contentLayout->removeWidget(ui->Breadcrumb);
    ui->contentLayout->removeItem(ui->statsLayout);
    ui->contentLayout->removeItem(ui->gridLayout);

    dashboardPageLayout->addWidget(ui->Breadcrumb);
    dashboardPageLayout->addLayout(ui->statsLayout);
    dashboardPageLayout->addLayout(ui->gridLayout);

    trackPage = new TrackWidget(stack);
    fleetPage = new FleetWidget(service, stack);

    stack->addWidget(dashboardPage); // index 0
    stack->addWidget(trackPage);     // index 1
    stack->addWidget(fleetPage);

    ui->contentLayout->addWidget(stack);

    const QList<QPushButton *> allNavButtons = {
        ui->btnDashboard, ui->btnNotifications, ui->btnFleet, ui->btnClients,
        ui->btnFinance, ui->btnTrack, ui->btnWorkshop, ui->btnSettings};

    auto setActiveNav = [this, allNavButtons](QPushButton *activeBtn, const QString &breadcrumbTitle) {
        for (QPushButton *btn : allNavButtons) {
            btn->setProperty("active", btn == activeBtn);
            btn->style()->unpolish(btn);
            btn->style()->polish(btn);
        }
        ui->Breadcrumb->setText(
            QString(R"(<span style="color: #8c98a4;">Carent /</span> <b>%1</b>)").arg(breadcrumbTitle));
    };

    connect(ui->btnDashboard, &QPushButton::clicked, this, [this, setActiveNav]() {
        stack->setCurrentIndex(0);
        setActiveNav(ui->btnDashboard, "Dashboard");
    });

    connect(ui->btnTrack, &QPushButton::clicked, this, [this, setActiveNav]() {
        stack->setCurrentIndex(1);
        setActiveNav(ui->btnTrack, "Śledź");
        trackPage->refreshPositions();
    });

    connect(ui->btnFleet, &QPushButton::clicked, this, [this, setActiveNav]() {
        stack->setCurrentWidget(fleetPage);
        setActiveNav(ui->btnFleet, "Flota");
    });
    connect(ui->ActionBtnBlue, &QPushButton::clicked, this, [this](){
        RentVehicleDialog rentDialog(service, this);

        if(rentDialog.exec() == QDialog::Accepted){
            auto newRental = rentDialog.createRental();

            if(!service->addRental(newRental)){
                QMessageBox::critical(this, "Błąd zapisu", "Nie udało się zapisać danych o wynajmie w bazie danych");
            }
        }
    });
}

 // namespace carent::ui

void DashboardWindow::applyShadow(QWidget *widget) {
    auto *shadow = new QGraphicsDropShadowEffect(widget);
    shadow->setBlurRadius(20);
    shadow->setOffset(0, 4);
    shadow->setColor(QColor(0, 0, 0, 18));
    widget->setGraphicsEffect(shadow);
}

void DashboardWindow::setupTable(QTableWidget *table) {
    table->verticalHeader()->setVisible(false);
    table->setShowGrid(false);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setFocusPolicy(Qt::NoFocus);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setDefaultSectionSize(44);
}

QWidget *DashboardWindow::createBadge(const QString &text, const QString &bgColor, const QString &textColor) {
    auto *container = new QWidget(this);
    auto *layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setAlignment(Qt::AlignCenter);

    auto *pill = new QLabel(text, container);
    pill->setStyleSheet(QString("background-color: %1; color: %2; border-radius: 10px; "
                                "padding: 4px 12px; font-weight: 600; font-size: 12px;")
                            .arg(bgColor, textColor));
    layout->addWidget(pill);
    return container;
}

void DashboardWindow::populateTables() {
    const DashboardData data = service->loadDashboardData();

    ui->tableRentals->clearContents();
    ui->tableRentals->setRowCount(data.rentals.size());

    for (int i = 0; i < data.rentals.size(); ++i) {
        const auto &r = data.rentals[i];
        auto carItem = new QTableWidgetItem(r.carName);

        QFont f = carItem->font();
        f.setBold(true);
        carItem->setFont(f);
        ui->tableRentals->setItem(i, 0, carItem);
        ui->tableRentals->setItem(i, 1, new QTableWidgetItem(r.clientName));
        ui->tableRentals->setItem(i, 2, new QTableWidgetItem(r.plate));
        QString bg = (r.daysLeft <= 2) ? "#fef3e6" : "#e8f4fd";
        QString fg = (r.daysLeft <= 2) ? "#d97724" : "#1e88e5";
        ui->tableRentals->setCellWidget(i, 3, createBadge(QString("%1 dni").arg(r.daysLeft), bg, fg));
    }

    ui->tableClients->clearContents();
    ui->tableClients->setRowCount(data.clients.size());
    QFont boldFont;
    boldFont.setBold(true);

    for (int i = 0; i < data.clients.size(); ++i) {
        const auto &c = data.clients[i];

        auto *nameItem = new QTableWidgetItem(c.fullName);
        nameItem->setFont(boldFont);
        ui->tableClients->setItem(i, 0, nameItem);
        ui->tableClients->setItem(i, 1, new QTableWidgetItem(c.activePlate));

        ui->tableClients->setCellWidget(i, 2, c.hasValidLicence ? createBadge("Ważne", "#e8f6ef", "#2e9f63") : createBadge("Nieważne", "#fceaea", "#d94343"));

        ui->tableClients->setCellWidget(i, 3, c.isActive ? createBadge("Aktywny", "#e8f6ef", "#2e9f63") : createBadge("Nieaktywny", "#fceaea", "#d94343"));
    }

    int totalVehicles = data.totalVehicles();

    ui->chartPlaceholder->setText(QString("%1\nPojazdów").arg(totalVehicles));
    ui->legFree->setText(QString(" Wolne - %1").arg(data.availableCount));
    ui->legRented->setText(QString(" Wynajęte - %1").arg(data.rentedCount));
    ui->legRepair->setText(QString(" Naprawa - %1").arg(data.serviceCount));

    ui->lblClientsKpiVal->setText(QString("%1").arg(data.clients.size()));
    ui->lblRentalsKpiVal->setText(QString("%1").arg(data.rentals.size()));

    auto *notificationsLayout = ui->notificationsListLayout;
    for (QWidget *row : notificationRows) {
        notificationsLayout->removeWidget(row);
        delete row;
    }
    notificationRows.clear();

    for (const auto &notification : data.notifications) {
        QString iconPath = ":/icons/bell.svg";
        QString iconColor = "#2B95D6";
        QString backgroundColor = "#e8f4fd";

        switch (notification.type) {
        case Notification::NotificationType::INSPECTION:
            iconPath = ":/icons/car-front.svg";
            iconColor = "#000000";
            backgroundColor = "#fef3e6";
            break;
        case Notification::NotificationType::ACCIDENT:
            iconPath = ":/icons/car-burst-solid-full.svg";
                iconColor = "#000000";
                backgroundColor = "#fef3e6";
                break;
        case Notification::NotificationType::MALFUNCTION:
            iconPath = ":/icons/warning.svg";
            iconColor = "#D9822B";
            backgroundColor = "#fef3e6";
            break;
        case Notification::NotificationType::RENTAL_ENDING:
        case Notification::NotificationType::NEW_RENTAL:
            break;
        }

        auto *row = new QWidget(ui->cardNotifications);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(12);

        auto *icon = new QLabel(row);
        icon->setFixedSize(38, 38);
        icon->setAlignment(Qt::AlignCenter);
        icon->setStyleSheet(QString("background: %1; border-radius: 8px;").arg(backgroundColor));
        icon->setPixmap(colorizeSvgPixmap(iconPath, QColor(iconColor), {18, 18}));

        auto *textLayout = new QVBoxLayout;
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(3);

        auto *title = new QLabel(notification.title, row);
        QFont titleFont = title->font();
        titleFont.setBold(!notification.isRead);
        title->setFont(titleFont);
        title->setTextFormat(Qt::PlainText);

        auto *message = new QLabel(notification.message, row);
        message->setTextFormat(Qt::PlainText);
        message->setWordWrap(true);
        message->setStyleSheet("color: #888; font-size: 12px;");

        textLayout->addWidget(title);
        textLayout->addWidget(message);
        if (!notification.entityDetails.isEmpty()) {
            auto *entityInfo = new QLabel(notification.entityDetails, row);
            entityInfo->setTextFormat(Qt::PlainText);
            entityInfo->setWordWrap(true);
            entityInfo->setStyleSheet("color: #64748b; font-size: 11px;");
            textLayout->addWidget(entityInfo);
        }

        rowLayout->addWidget(icon);
        rowLayout->addLayout(textLayout, 1);
        auto *timeLabel = new QLabel(relativeTimeText(notification.createdAt), row);
        timeLabel->setAlignment(Qt::AlignRight | Qt::AlignTop);
        timeLabel->setStyleSheet("color: #94a3b8; font-size: 11px;");

        timeLabel->setToolTip(notification.createdAt.toString("dd/MM/yyyy HH:mm:ss"));
        rowLayout->addWidget(timeLabel);
        notificationsLayout->addWidget(row);
        notificationRows.append(row);

        new NotificationDoubleClickFilter(row, [this, notification, title]() {
            if (!notification.isRead && service->markNotificationAsRead(notification.id)) {
                QFont readFont = title->font();
                readFont.setBold(false);
                title->setFont(readFont);
            }
        });
    }

    if (data.notifications.isEmpty()) {
        auto *emptyLabel = new QLabel("Brak powiadomień", ui->notificationsContainer);
        emptyLabel->setStyleSheet("color: #888;");
        notificationsLayout->addWidget(emptyLabel);
        notificationRows.append(emptyLabel);
    }
}