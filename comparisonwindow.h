#ifndef COMPARISONWINDOW_H
#define COMPARISONWINDOW_H

#include <QDialog>
#include "simulationstats.h"

QT_BEGIN_NAMESPACE
namespace Ui { class Form; }
QT_END_NAMESPACE

class comparisonwindow : public QDialog
{
    Q_OBJECT

public:
    explicit comparisonwindow(const SimulationStats& fixed,
                              const SimulationStats& greedy,
                              QWidget *parent = nullptr);
    ~comparisonwindow() override;

private:
    Ui::Form *ui = nullptr;
};

#endif // COMPARISONWINDOW_H
