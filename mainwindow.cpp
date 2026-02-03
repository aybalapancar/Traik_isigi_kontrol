#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "comparisonwindow.h"

#include <QRandomGenerator>
#include <QComboBox>

// ===================== CONSTRUCTOR =====================
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow),
    timer(new QTimer(this))
{
    ui->setupUi(this);

    // ---- Algorithm Combo ----
    ui->comboAlgorithm->clear();
    ui->comboAlgorithm->addItem("Fixed-Time");
    ui->comboAlgorithm->addItem("Greedy");

    // ---- SpinBox ranges ----
    ui->spinNorth->setRange(0, 100);
    ui->spinSouth->setRange(0, 100);
    ui->spinEast->setRange(0, 100);
    ui->spinWest->setRange(0, 100);

    // ---- Timer ----
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout,
            this, &MainWindow::stepSimulation);

    // ---- Combo signals ----
    connect(ui->comboScenario,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &MainWindow::on_comboScenario_currentIndexChanged);

    connect(ui->comboAlgorithm,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &MainWindow::on_comboAlgorithm_currentIndexChanged);

    // ---- Initial state ----
    applyScenarioUI(ui->comboScenario->currentIndex());
    resetSimulation();
}

// ===================== DESTRUCTOR =====================
MainWindow::~MainWindow()
{
    delete ui;
}

// ===================== BUTTONS =====================
void MainWindow::on_btnStart_clicked()
{
    if (!timer->isActive()) {
        elapsed.restart();
        timer->start();
    }
}

void MainWindow::on_btnStop_clicked()
{
    timer->stop();
}

void MainWindow::on_btnCompare_clicked()
{
    timer->stop();

    const int durationSec = 300; // 5 dk
    SimulationStats fixed  = runOffline("Fixed-Time", durationSec);
    SimulationStats greedy = runOffline("Greedy", durationSec);

    comparisonwindow dlg(fixed, greedy, this);
    dlg.exec();
}

// ===================== COMBOS =====================
void MainWindow::on_comboAlgorithm_currentIndexChanged(int)
{
    resetSimulation();
}

void MainWindow::on_comboScenario_currentIndexChanged(int index)
{
    applyScenarioUI(index);
    resetSimulation();
}

// ===================== SCENARIO =====================
void MainWindow::applyScenarioUI(int index)
{
    if (index == 0)
        currentScenario = TrafficScenario::Calm;
    else if (index == 1)
        currentScenario = TrafficScenario::RushHour;
    else
        currentScenario = TrafficScenario::Custom;

    ui->groupCustomScenario->setVisible(index == 2);
}

void MainWindow::getScenarioProb(int& pN, int& pS, int& pE, int& pW) const
{
    if (currentScenario == TrafficScenario::Calm) {
        pN = 20; pS = 15; pE = 12; pW = 10;
    }
    else if (currentScenario == TrafficScenario::RushHour) {
        pN = 60; pS = 55; pE = 45; pW = 40;
    }
    else {
        pN = ui->spinNorth->value();
        pS = ui->spinSouth->value();
        pE = ui->spinEast->value();
        pW = ui->spinWest->value();
    }
}

// ===================== RESET =====================
void MainWindow::resetSimulation()
{
    timer->stop();

    while (!qNorth.empty()) qNorth.pop();
    while (!qSouth.empty()) qSouth.pop();
    while (!qEast.empty())  qEast.pop();
    while (!qWest.empty())  qWest.pop();

    t = 0;
    greenNS = true;
    accMs = 0;
    greedyHold = 0;

    totalWaitSec = 0;
    passedCars = 0;
    switchCount = 0;

    updateUiLight();
    updateUiCounters();

    if (ui->lblAlgo)
        ui->lblAlgo->setText("Algoritma: " + ui->comboAlgorithm->currentText());
}

// ===================== UI =====================
void MainWindow::updateUiLight()
{
    ui->lblGreen->setText(
        greenNS
            ? "YEŞİL IŞIK: KUZEY - GÜNEY"
            : "YEŞİL IŞIK: DOĞU - BATI"
        );
}

void MainWindow::updateUiCounters()
{
    ui->lblNorth->setText("Kuzey: " + QString::number((int)qNorth.size()));
    ui->lblSouth->setText("Güney: " + QString::number((int)qSouth.size()));
    ui->lblEast ->setText("Doğu: "  + QString::number((int)qEast.size()));
    ui->lblWest ->setText("Batı: "  + QString::number((int)qWest.size()));
}

// ===================== TRAFFIC =====================
void MainWindow::generateTraffic(int nowT,
                                 int pN, int pS, int pE, int pW,
                                 std::queue<int>& n,
                                 std::queue<int>& s,
                                 std::queue<int>& e,
                                 std::queue<int>& w) const
{
    if (QRandomGenerator::global()->bounded(100) < pN) n.push(nowT);
    if (QRandomGenerator::global()->bounded(100) < pS) s.push(nowT);
    if (QRandomGenerator::global()->bounded(100) < pE) e.push(nowT);
    if (QRandomGenerator::global()->bounded(100) < pW) w.push(nowT);
}

int MainWindow::passCapacityPerSecond(const QString& algoName) const
{
    return (algoName == "Greedy") ? 2 : 1;
}

void MainWindow::serveOneFromGreen(int nowT,
                                   bool greenNs,
                                   std::queue<int>& n,
                                   std::queue<int>& s,
                                   std::queue<int>& e,
                                   std::queue<int>& w,
                                   long long& waitSum,
                                   int& passed)
{
    auto serve = [&](std::queue<int>& q){
        if (!q.empty()) {
            int arrive = q.front();
            q.pop();
            waitSum += (nowT - arrive);
            passed++;
        }
    };

    if (greenNs) {
        if (!n.empty()) serve(n);
        else if (!s.empty()) serve(s);
    } else {
        if (!e.empty()) serve(e);
        else if (!w.empty()) serve(w);
    }
}

// ===================== REALTIME SIM =====================
void MainWindow::stepSimulation()
{
    t++;

    int pN,pS,pE,pW;
    getScenarioProb(pN,pS,pE,pW);

    generateTraffic(t, pN,pS,pE,pW,
                    qNorth,qSouth,qEast,qWest);

    const QString algo = ui->comboAlgorithm->currentText();

    if (algo == "Fixed-Time") {
        accMs += elapsed.restart();
        if (accMs >= fixedPhaseSeconds * 1000LL) {
            greenNS = !greenNS;
            switchCount++;
            accMs = 0;
        }
    }
    else {
        int ns = (int)qNorth.size() + (int)qSouth.size();
        int ew = (int)qEast.size()  + (int)qWest.size();

        if (!(ns == 0 && ew == 0)) {
            if (greedyHold <= 0) {
                bool newGreen = (ns >= ew);
                if (newGreen != greenNS) {
                    greenNS = newGreen;
                    switchCount++;
                }
                greedyHold = greedyHoldSeconds;
            }
            else {
                greedyHold--;
            }
        }
    }

    int cap = passCapacityPerSecond(algo);
    while (cap-- > 0) {
        serveOneFromGreen(t, greenNS,
                          qNorth,qSouth,qEast,qWest,
                          totalWaitSec, passedCars);
    }

    updateUiLight();
    updateUiCounters();
}

// ===================== OFFLINE SIM =====================
SimulationStats MainWindow::runOffline(const QString& algoName,
                                       int durationSec) const
{
    std::queue<int> n,s,e,w;

    bool greenNs = true;
    int switches = 0;
    int phase = 0;
    int hold = 0;

    long long waitSum = 0;
    int passed = 0;

    QRandomGenerator rng(123456);

    int pN,pS,pE,pW;
    getScenarioProb(pN,pS,pE,pW);

    for (int nowT = 1; nowT <= durationSec; ++nowT)
    {
        if ((int)rng.bounded(100) < pN) n.push(nowT);
        if ((int)rng.bounded(100) < pS) s.push(nowT);
        if ((int)rng.bounded(100) < pE) e.push(nowT);
        if ((int)rng.bounded(100) < pW) w.push(nowT);

        if (algoName == "Fixed-Time") {
            phase++;
            if (phase >= fixedPhaseSeconds) {
                greenNs = !greenNs;
                switches++;
                phase = 0;
            }
        }
        else {
            int ns = (int)n.size() + (int)s.size();
            int ew = (int)e.size() + (int)w.size();

            if (!(ns == 0 && ew == 0)) {
                if (hold <= 0) {
                    bool newGreen = (ns >= ew);
                    if (newGreen != greenNs) {
                        greenNs = newGreen;
                        switches++;
                    }
                    hold = greedyHoldSeconds;
                }
                else {
                    hold--;
                }
            }
        }

        int cap = passCapacityPerSecond(algoName);
        while (cap-- > 0) {
            auto serve = [&](std::queue<int>& q){
                if (!q.empty()) {
                    waitSum += (nowT - q.front());
                    q.pop();
                    passed++;
                }
            };

            if (greenNs) {
                if (!n.empty()) serve(n);
                else if (!s.empty()) serve(s);
            }
            else {
                if (!e.empty()) serve(e);
                else if (!w.empty()) serve(w);
            }
        }
    }

    SimulationStats st;
    st.algoName = algoName;
    st.totalPassed = passed;
    st.totalSwitches = switches;
    st.avgWaitSec = passed ? (double)waitSum / passed : 0.0;
    st.throughputPerMin = passed / (durationSec / 60.0);
    st.totalCostTL = waitSum * 0.02 + switches * 0.10;

    return st;
}
