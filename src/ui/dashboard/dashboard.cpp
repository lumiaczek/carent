#include "dashboard.h"
#include "../svg_helper.h"
#include "ui_dashboard.h"
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>

using namespace carent::ui;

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

    ui->iconNotif1->setPixmap(colorizeSvgPixmap(":/icons/warning.svg", QColor("#D9822B"), {18, 18}));
    ui->iconNotif2->setPixmap(colorizeSvgPixmap(":/icons/bell.svg", QColor("#2B95D6"), {18, 18}));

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
}

namespace carent::ui {

FleetWidget::FleetWidget(DashboardService *service, QWidget *parent)
    : QWidget(parent), ui(nullptr) {
    auto *layout = new QVBoxLayout(this);
    auto *header = new QHBoxLayout;
    auto *title = new QLabel("Flota", this);
    auto *refreshButton = new QPushButton("Odśwież flotę", this);
    auto *table = new QTableWidget(this);

    table->setColumnCount(4);
    table->setHorizontalHeaderLabels({"Pojazd", "Klient", "Rejestracja", "Do końca"});
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    header->addWidget(title);
    header->addStretch();
    header->addWidget(refreshButton);
    layout->addLayout(header);
    layout->addWidget(table);

    const auto refresh = [service, table]() {
        const DashboardData data = service->loadDashboardData();
        table->setRowCount(data.rentals.size());

        for (int row = 0; row < data.rentals.size(); ++row) {
            const auto &rental = data.rentals[row];
            table->setItem(row, 0, new QTableWidgetItem(rental.carName));
            table->setItem(row, 1, new QTableWidgetItem(rental.clientName));
            table->setItem(row, 2, new QTableWidgetItem(rental.plate));
            table->setItem(row, 3, new QTableWidgetItem(QString("%1 dni").arg(rental.daysLeft)));
        }
    };

    QObject::connect(refreshButton, &QPushButton::clicked, this, refresh);
    QObject::connect(service, &DashboardService::dataChanged, this, refresh);
    refresh();
}

FleetWidget::~FleetWidget() = default;

} // namespace carent::ui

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
    ui->legFree->setText(QString("🟦  Wolne - %1").arg(data.availableCount));
    ui->legRented->setText(QString("🟩  Wynajęte - %1").arg(data.rentedCount));
    ui->legRepair->setText(QString("🟧  Naprawa - %1").arg(data.serviceCount));

    ui->lblClientsKpiVal->setText(QString("%1").arg(data.clients.size()));
    ui->lblRentalsKpiVal->setText(QString("%1").arg(data.rentals.size()));
}