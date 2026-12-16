#pragma once

#include <QCheckBox>
#include <QGridLayout>
#include <QSlider>
#include <QWidget>

#include "palette/coloradjustment.h"

// The settings to adjust the selected colors with, shown in the palette panel, which previews them while they change
class AdjustColorsWidget : public QWidget {
    Q_OBJECT

public:
    explicit AdjustColorsWidget(QWidget *parent = nullptr);

    [[nodiscard]] ColorAdjustment adjustment() const;
    void reset();

signals:
    void adjustmentChanged();
    void accepted();
    void rejected();

private:
    QSlider *addSlider(QGridLayout *layout, const QString &label, int limit, const QString &unit);

    QSlider *hueSlider;
    QSlider *saturationSlider;
    QSlider *brightnessSlider;
    QCheckBox *evenStepsCheckBox;
};
