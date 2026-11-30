#include "track.h"
#include "ui_track.h"
#include <QDateTime>
#include <QDebug>
#include <QUrl>
#include <QWebEngineSettings>
#include <QWebEngineView>
#include <cstdio>

using namespace carent::ui;

TrackWidget::TrackWidget(QWidget *parent)
    : QWidget(parent), ui(new Ui::TrackWidget) {
    std::fprintf(stderr, ">>> TrackWidget ctor\n");
    std::fflush(stderr);

    ui->setupUi(this);

    webView = new QWebEngineView(ui->mapContainer);
    webView->settings()->setAttribute(QWebEngineSettings::LocalContentCanAccessRemoteUrls, true);
    webView->settings()->setAttribute(QWebEngineSettings::LocalContentCanAccessFileUrls, true);

    ui->mapContainerLayout->addWidget(webView);

    connect(ui->btnRefresh, &QPushButton::clicked, this, &TrackWidget::onRefreshClicked);

    connect(webView, &QWebEngineView::loadFinished, this, [this](bool ok) {
        qDebug() << "Map loadFinished:" << ok << "url:" << webView->url() << "size:" << webView->size();
    });

    webView->setUrl(QUrl("qrc:/index.html"));
    refreshPositions();
}

TrackWidget::~TrackWidget() {
    delete ui;
}

void TrackWidget::refreshPositions() {
    ++refreshCounter;
    if (webView && webView->page()) {
        const QString now = QDateTime::currentDateTime().toString("HH:mm:ss");
        qDebug() << "TrackWidget refreshPositions #" << refreshCounter << "at" << now;
        // Przykład wywołania funkcji w JS, jeśli zdefiniujesz ją w index.html:
        // webView->page()->runJavaScript(
        //     QString("window.refreshMap && window.refreshMap(%1, '%2');").arg(refreshCounter).arg(now));
    }
}

void TrackWidget::onRefreshClicked() {
    refreshPositions();
    if (webView) {
        webView->reload();
    }
}