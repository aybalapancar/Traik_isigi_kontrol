#include "comparisonwindow.h"
#include "ui_comparisonwindow.h"

#include <QChart>
#include <QChartView>
#include <QBarSeries>
#include <QBarSet>
#include <QValueAxis>
#include <QBarCategoryAxis>
#include <QPainter>

// ------------------- Yardımcı grafik -------------------
static QChartView* makeChart(const QString& title,
                             const QString& yLabel,
                             double fixedVal,
                             double greedyVal)
{
    QBarSet *fixedSet  = new QBarSet("Fixed-Time");
    QBarSet *greedySet = new QBarSet("Greedy");

    *fixedSet  << fixedVal;
    *greedySet << greedyVal;

    QBarSeries *series = new QBarSeries();
    series->append(fixedSet);
    series->append(greedySet);

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(title);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->setBackgroundBrush(Qt::white);

    QBarCategoryAxis *axisX = new QBarCategoryAxis();
    axisX->append("Karşılaştırma");
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis();
    axisY->setTitleText(yLabel);
    axisY->setRange(0, qMax(fixedVal, greedyVal) * 1.2 + 1);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    QChartView *view = new QChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);
    view->setAutoFillBackground(true);

    return view;
}

// ------------------- Pencere -------------------
comparisonwindow::comparisonwindow(const SimulationStats& fixed,
                                   const SimulationStats& greedy,
                                   QWidget *parent)
    : QDialog(parent),
    ui(new Ui::Form)
{
    ui->setupUi(this);

    setWindowTitle("Greedy vs Fixed-Time Karşılaştırma");
    resize(900, 650);
    setStyleSheet("background-color: white;");

    ui->verticalLayoutWait->addWidget(
        makeChart("Ortalama Bekleme Süresi", "sn",
                  fixed.avgWaitSec, greedy.avgWaitSec)
        );

    ui->verticalLayoutThroughput->addWidget(
        makeChart("Verim", "araç/dk",
                  fixed.throughputPerMin, greedy.throughputPerMin)
        );

    ui->verticalLayoutCost->addWidget(
        makeChart("Toplam Maliyet", "TL",
                  fixed.totalCostTL, greedy.totalCostTL)
        );
}

comparisonwindow::~comparisonwindow()
{
    delete ui;
}
