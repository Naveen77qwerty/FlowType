#pragma once

#include <QMainWindow>

class QCloseEvent;
class QLabel;
class QStackedWidget;

namespace typing::ui {
class PracticeView;
class TeachingView;
}

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QStackedWidget *stack_ = nullptr;
    QWidget *homePage_ = nullptr;
    typing::ui::PracticeView *practiceView_ = nullptr;
    typing::ui::TeachingView *teachingView_ = nullptr;
    QLabel *homeStatusLabel_ = nullptr;
};
