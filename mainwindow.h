#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QElapsedTimer>
#include <queue>

#include "simulationstats.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

enum class TrafficScenario
{
    Calm,
    RushHour,
    Custom
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_btnStart_clicked();
    void on_btnStop_clicked();
    void on_btnCompare_clicked();
    void on_comboScenario_currentIndexChanged(int index);
    void on_comboAlgorithm_currentIndexChanged(int index);
    void stepSimulation();

private:
    Ui::MainWindow *ui = nullptr;
    QTimer *timer = nullptr;
    QElapsedTimer elapsed;

    // realtime sim state
    int t = 0;
    bool greenNS = true;

    // fixed-time
    int fixedPhaseSeconds = 30;
    qint64 accMs = 0;

    // greedy stabilization
    int greedyHold = 0;
    int greedyHoldSeconds = 5;

    // queues store arrival time (seconds)
    std::queue<int> qNorth, qSouth, qEast, qWest;

    // wait stats (realtime)
    long long totalWaitSec = 0;
    int passedCars = 0;
    int switchCount = 0;

    // scenario
    TrafficScenario currentScenario = TrafficScenario::Calm;

    // helpers
    void resetSimulation();
    void applyScenarioUI(int index);

    void generateTraffic(int nowT,
                         int pN, int pS, int pE, int pW,
                         std::queue<int>& n,
                         std::queue<int>& s,
                         std::queue<int>& e,
                         std::queue<int>& w) const;

    void updateUiLight();
    void updateUiCounters();

    int passCapacityPerSecond(const QString& algoName) const;
    void serveOneFromGreen(int nowT,
                           bool greenNs,
                           std::queue<int>& n,
                           std::queue<int>& s,
                           std::queue<int>& e,
                           std::queue<int>& w,
                           long long& waitSum,
                           int& passed);

    // offline compare sim (this is what feeds charts)
    SimulationStats runOffline(const QString& algoName, int durationSec) const;

    void getScenarioProb(int& pN, int& pS, int& pE, int& pW) const;
};

#endif // MAINWINDOW_H
