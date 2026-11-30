#pragma once

#include <QWidget>

class QWebEngineView;

QT_BEGIN_NAMESPACE
namespace Ui {
class TrackWidget;
}
QT_END_NAMESPACE

namespace carent::ui {

class TrackWidget : public QWidget {
    Q_OBJECT

public:
    explicit TrackWidget(QWidget *parent = nullptr);
    ~TrackWidget() override;

    void refreshPositions();

private slots:
    void onRefreshClicked();

private:
    QString resolveMapHtmlPath() const;

    Ui::TrackWidget *ui;
    QWebEngineView *webView = nullptr;
    int refreshCounter = 0;
};

} // namespace carent::ui