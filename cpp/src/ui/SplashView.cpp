#include "ui/SplashView.h"

#include "ui/Theme.h"
#include "ui/TypewriterText.h"

#include <QByteArray>
#include <QLabel>
#include <QPainter>
#include <QProgressBar>
#include <QRandomGenerator>
#include <QSvgRenderer>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>

#include <algorithm>

namespace typing::ui {
namespace {
constexpr char32_t kLetters[] = U"flowtype";
constexpr int kLetterCount = 8;
constexpr auto kLogoSvg = R"svg(
<svg xmlns="http://www.w3.org/2000/svg" width="192" height="80" viewBox="0 0 192 80">
  <rect x="1" y="1" width="190" height="78" rx="14" fill="$SURFACE$" stroke="$BORDER$" stroke-width="2"/>
  <g font-family="sans-serif" font-size="15" font-weight="700" text-anchor="middle">
    <g fill="$KEY$" stroke="$BORDER$" stroke-width="1.5">
      <rect x="10" y="10" width="36" height="26" rx="6"/><rect x="55" y="10" width="36" height="26" rx="6"/>
      <rect x="100" y="10" width="36" height="26" rx="6"/><rect x="145" y="10" width="36" height="26" rx="6"/>
      <rect x="10" y="44" width="36" height="26" rx="6"/><rect x="55" y="44" width="36" height="26" rx="6"/>
      <rect x="100" y="44" width="36" height="26" rx="6"/><rect x="145" y="44" width="36" height="26" rx="6"/>
    </g>
    <g fill="$TEXT$">
      <text x="28" y="29">F</text><text x="73" y="29">L</text><text x="118" y="29">O</text><text x="163" y="29">W</text>
      <text x="28" y="63">T</text><text x="73" y="63">Y</text><text x="118" y="63">P</text><text x="163" y="63">E</text>
    </g>
  </g>
</svg>)svg";
}  // namespace

const char32_t *SplashView::logoLetters() noexcept { return kLetters; }

class SplashLogoWidget final : public QWidget {
public:
    explicit SplashLogoWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setFixedSize(192, 80);
        setAccessibleName(QStringLiteral("FlowType_ keyboard logo"));
    }

    void setPressedKey(int key) {
        pressedKey_ = key;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        const auto tokens = theme::fromPalette(palette());
        QByteArray svg(kLogoSvg);
        svg.replace("$SURFACE$", tokens.surface.name().toUtf8());
        svg.replace("$BORDER$", palette().color(QPalette::Mid).name().toUtf8());
        svg.replace("$KEY$", tokens.keyCap.name().toUtf8());
        svg.replace("$TEXT$", tokens.keyText.name().toUtf8());

        QPainter painter(this);
        QSvgRenderer renderer(svg);
        renderer.render(&painter, rect());
        if (pressedKey_ < 0 || pressedKey_ >= kLetterCount) {
            return;
        }

        const int column = pressedKey_ % 4;
        const int row = pressedKey_ / 4;
        const QRectF keyRect(10 + column * 45, 10 + row * 34, 36, 26);
        painter.setPen(QPen(tokens.target, 2));
        painter.setBrush(tokens.target);
        painter.drawRoundedRect(keyRect, 6, 6);
        painter.setPen(tokens.dark ? Qt::black : Qt::white);
        QFont keyFont = font();
        keyFont.setPixelSize(15);
        keyFont.setBold(true);
        painter.setFont(keyFont);
        painter.drawText(keyRect, Qt::AlignCenter, QChar::fromLatin1(static_cast<char>(kLetters[pressedKey_])).toUpper());
    }

private:
    int pressedKey_ = -1;
};

SplashView::SplashView(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("splashView"));
    setAccessibleName(QStringLiteral("FlowType_ is loading"));

    title_ = new typewriter::TypewriterLabel(QStringLiteral("FlowType_"), this);
    title_->setObjectName(QStringLiteral("splashTitle"));
    theme::setTextRole(title_, theme::TextRole::Title);
    title_->setAlignment(Qt::AlignCenter);
    nameSequence_ = new typewriter::Sequence(this, 1);
    nameSequence_->addGroup({title_});

    logo_ = new SplashLogoWidget(this);
    logo_->setObjectName(QStringLiteral("splashLogo"));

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
    layout->addWidget(title_);
    layout->addWidget(logo_, 0, Qt::AlignHCenter);
    layout->addWidget(bar_, 0, Qt::AlignHCenter);
    layout->addWidget(caption);
    layout->addStretch(1);

    letterTimer_ = new QTimer(this);
    connect(letterTimer_, &QTimer::timeout, this, &SplashView::lightNextKey);
    doneTimer_ = new QTimer(this);
    doneTimer_->setSingleShot(true);
    connect(doneTimer_, &QTimer::timeout, this, [this]() {
        nameSequence_->finish();  // the whole name is there when loading ends, however short the load was
        emit finished();
    });
    barAnimation_ = new QVariantAnimation(this);
    barAnimation_->setStartValue(0);
    barAnimation_->setEndValue(100);
    connect(barAnimation_, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        bar_->setValue(value.toInt());
    });
}

void SplashView::start(int durationMs) {
    durationMs = std::max(durationMs, 1);
    nextKey_ = 0;
    lastKey_ = -1;
    logo_->setPressedKey(-1);
    bar_->setValue(0);
    // The name is typed over the first part of the load, so it is complete a moment before the screen goes.
    nameSequence_->setInterval(static_cast<int>(durationMs * 0.7 / std::max(1, title_->typedLength())));
    nameSequence_->start();
    // Eight key clicks plus a short rest before the page changes.
    letterTimer_->start(std::max(1, durationMs / (kLetterCount + 1)));
    barAnimation_->stop();
    barAnimation_->setDuration(durationMs);
    barAnimation_->start();
    doneTimer_->start(durationMs);
}

void SplashView::lightNextKey() {
    if (nextKey_ >= kLetterCount) {
        letterTimer_->stop();
        logo_->setPressedKey(-1);
        return;
    }
    int key = static_cast<int>(QRandomGenerator::global()->bounded(kLetterCount));
    if (key == lastKey_) {
        key = (key + 1) % kLetterCount;
    }
    logo_->setPressedKey(key);
    lastKey_ = key;
    ++nextKey_;
}

}  // namespace typing::ui
