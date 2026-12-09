#pragma once

#include "application/ContentRepository.h"

#include <QWidget>

#include <memory>

class QComboBox;
class QLabel;
class QPushButton;

namespace typing::ui {

class LiveTypingWidget;

/// Practice mode screen: category/difficulty selection, New Prompt / Restart
/// controls, and the live typing widget. Metrics/results are deferred to Prompt 05.
class PracticeView final : public QWidget {
    Q_OBJECT

public:
    explicit PracticeView(
        std::shared_ptr<application::ContentRepository> contentRepository,
        QWidget *parent = nullptr);

    void focusTypingArea();

signals:
    void backRequested();

private slots:
    void loadNextPrompt();
    void restartPrompt();

private:
    [[nodiscard]] application::PracticeFilter currentFilter() const;

    std::shared_ptr<application::ContentRepository> contentRepository_;
    QComboBox *categoryCombo_ = nullptr;
    QComboBox *difficultyCombo_ = nullptr;
    QLabel *promptMetaLabel_ = nullptr;
    LiveTypingWidget *typingWidget_ = nullptr;
    QPushButton *newPromptButton_ = nullptr;
    QPushButton *restartButton_ = nullptr;
    QPushButton *backButton_ = nullptr;
};

}  // namespace typing::ui
