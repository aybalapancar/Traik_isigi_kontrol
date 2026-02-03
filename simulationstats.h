#ifndef SIMULATIONSTATS_H
#define SIMULATIONSTATS_H

#include <QString>

struct SimulationStats
{
    QString algoName;

    double avgWaitSec = 0.0;        // Ortalama bekleme (sn)
    double throughputPerMin = 0.0;  // Araç/dk
    double totalCostTL = 0.0;       // TL

    int totalPassed = 0;            // Geçen toplam araç
    int totalSwitches = 0;          // Işık değişim sayısı
};

#endif
