#pragma once

#include <QDialog>
#include <QSharedPointer>
#include "vehicles/Vehicle.h"

QT_BEGIN_NAMESPACE
namespace Ui { class AddVehicleDialog; }
QT_END_NAMESPACE

namespace carent::ui {

class AddVehicleDialog : public QDialog {
    Q_OBJECT

public:
    explicit AddVehicleDialog(QWidget *parent = nullptr);
    ~AddVehicleDialog() override;

    QSharedPointer<Vehicle> createVehicle() const;

private slots:
    void onSaveClicked();

private:
    Ui::AddVehicleDialog *ui;
};

} // namespace carent::ui