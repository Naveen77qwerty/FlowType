#include "ui/SplashView.h"

#include "ui/KeyboardWidget.h"
#include "ui/Theme.h"

#include <QLabel>
#include <QProgressBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>

namespace typing::ui {
namespace {
constexpr char32_t kLetters[] = U"flowtype";
constexpr int kLetterCount = 8;
}  // namespace

const char32_t *SplashView::logoLetters() noexcept { return kLetters; }

SplashView::SplashView(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("splashView"));
    setAccessibleName(QStringLiteral("FlowType is loading"));

    auto *title = new QLabel(QStringLiteral("FlowType"), this);
    title->setObjectName(QStringLiteral("splashTitle"));
    theme::setTextRole(title, theme::TextRole::Title);
    title->setAlignment(Qt::AlignCenter);

    logo_ = new KeyboardWidget(this);
    logo_->setObjectName(QStringLiteral("splashLogo"));
    logo_->setGuideVisible(false);
    logo_->setMaximumWidth(640);
    logo_->setAccessibleName(QStringLiteral("FlowType logo, a keyboard"));

    bar_ = new QProgressBar(this);
    bar_->setObjectName(QStringLiteral("splashProgress"));
    bar_->setRange(0, 100);
    bar_->setTextVisible(false);
    bar_->setFixedHeight(4);
    bar_->setMaximumWidth(320);
    bar_->setStyleSheet(theme::progressLineStyleSheet());
    bar_->setAccessibleName(QStringLiteral("Loading progress"));

    auto *caption = new QLabel(QStringLiteral("Loading…"), this);
    caption->setAlignment(Qt::AlignCenter);

    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(theme::metrics::spacing * 2);
    layout->addStretch(1);
    layout->addWidget(title);
    layout->addWidget(logo_, 0, Qt::AlignHCenter);
    layout->addWidget(bar_, 0, Qt::AlignHCenter);
    layout->addWidget(caption);
    layout->addStretch(1);

    letterTimer_ = new QTimer(this);
    connect(letterTimer_, &QTimer::timeout, this, &SplashView::lightNextLetter);
    doneTimer_ = new QTimer(this);
    doneTimer_->setSingleShot(true);
    connect(doneTimer_, &QTimer::timeout, this, &SplashView::finished);
    barAnimation_ = new QVariantAnimation(this);
    barAnimation_->setStartValue(0);
    barAnimation_->setEndValue(100);
    connect(barAnimation_, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        bar_->setValue(value.toInt());
    });
}

void SplashView::start(int durationMs) {
    durationMs = std::max(durationMs, 1);
    nextLetter_ = 0;
    logo_->setTarget(0);
    bar_->setValue(0);
    // Eight letters plus a short rest on the full word before the page changes.
    letterTimer_->start(std::max(1, durationMs / (kLetterCount + 1)));
    barAnimation_->stop();
    barAnimation_->setDuration(durationMs);
    barAnimation_->start();
    doneTimer_->start(durationMs);
}

void SplashView::lightNextLetter() {
    if (nextLetter_ >= kLetterCount) {
        letterTimer_->stop();
        logo_->setTarget(0);
        return;
    }
    logo_->setTarget(kLetters[nextLetter_]);
    logo_->flashPressed(kLetters[nextLetter_]);
    ++nextLetter_;
}

}  // namespace typing::ui
