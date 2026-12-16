#include "adjustcolorswidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

AdjustColorsWidget::AdjustColorsWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    auto *sliders = new QGridLayout();
    sliders->setSpacing(4);
    this->hueSlider = this->addSlider(sliders, "Hue:", 180, QChar(0xB0));
    this->saturationSlider = this->addSlider(sliders, "Saturation:", 100, "%");
    this->brightnessSlider = this->addSlider(sliders, "Brightness:", 100, "%");
    this->setFocusProxy(this->hueSlider);
    layout->addLayout(sliders);

    this->evenStepsCheckBox = new QCheckBox("Even steps to black");
    this->evenStepsCheckBox->setToolTip("Fill each selected ramp from its brightest color in even steps to black");
    layout->addWidget(this->evenStepsCheckBox);

    auto *resetButton = new QPushButton("Reset");
    auto *cancelButton = new QPushButton("Cancel");
    auto *applyButton = new QPushButton("Apply");
    auto *buttons = new QHBoxLayout();
    for (QPushButton *button : { resetButton, cancelButton, applyButton }) {
        button->setMinimumWidth(45);
        buttons->addWidget(button);
    }
    layout->addLayout(buttons);

    QObject::connect(this->evenStepsCheckBox, &QCheckBox::toggled, this, &AdjustColorsWidget::adjustmentChanged);
    QObject::connect(resetButton, &QPushButton::clicked, this, &AdjustColorsWidget::reset);
    QObject::connect(cancelButton, &QPushButton::clicked, this, &AdjustColorsWidget::rejected);
    QObject::connect(applyButton, &QPushButton::clicked, this, &AdjustColorsWidget::accepted);

    auto *escape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escape->setContext(Qt::WidgetWithChildrenShortcut);
    QObject::connect(escape, &QShortcut::activated, this, &AdjustColorsWidget::rejected);
}

QSlider *AdjustColorsWidget::addSlider(QGridLayout *layout, const QString &label, int limit, const QString &unit)
{
    auto *slider = new QSlider(Qt::Horizontal);
    slider->setRange(-limit, limit);
    slider->setPageStep(10);
    slider->setMinimumWidth(60);

    auto *spinBox = new QSpinBox();
    spinBox->setRange(-limit, limit);
    spinBox->setSuffix(unit);

    const int row = layout->rowCount();
    layout->addWidget(new QLabel(label), row, 0);
    layout->addWidget(slider, row, 1);
    layout->addWidget(spinBox, row, 2);

    QObject::connect(slider, &QSlider::valueChanged, spinBox, &QSpinBox::setValue);
    QObject::connect(spinBox, QOverload<int>::of(&QSpinBox::valueChanged), slider, &QSlider::setValue);
    QObject::connect(slider, &QSlider::valueChanged, this, &AdjustColorsWidget::adjustmentChanged);
    return slider;
}

ColorAdjustment AdjustColorsWidget::adjustment() const
{
    ColorAdjustment adjustment;
    adjustment.hue = this->hueSlider->value();
    adjustment.saturation = this->saturationSlider->value();
    adjustment.brightness = this->brightnessSlider->value();
    adjustment.evenSteps = this->evenStepsCheckBox->isChecked();
    return adjustment;
}

void AdjustColorsWidget::reset()
{
    {
        // a single preview for all of the settings
        const QSignalBlocker blocker(this);
        this->hueSlider->setValue(0);
        this->saturationSlider->setValue(0);
        this->brightnessSlider->setValue(0);
        this->evenStepsCheckBox->setChecked(false);
    }
    emit this->adjustmentChanged();
}
