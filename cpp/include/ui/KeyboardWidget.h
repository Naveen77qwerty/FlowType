#pragma once

#include <QWidget>

#include <string>
#include <vector>

namespace typing::ui {

class KeyboardWidget final : public QWidget {
    Q_OBJECT
public:
    explicit KeyboardWidget(QWidget *parent = nullptr);
    void setLessonKeys(const std::vector<std::string>& keyIds);
    void setTarget(char32_t expected);
    void flashPressed(char32_t typed);
    void flashWrong(char32_t typed);
    void setGuideVisible(bool visible);
    void setHighContrast(bool enabled);
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;
    [[nodiscard]] bool hasHeightForWidth() const override;
    [[nodiscard]] int heightForWidth(int width) const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void setFlash(char32_t typed, bool wrong);
    std::vector<std::string> lessonKeys_;
    char32_t target_ = 0;
    char32_t flashKey_ = 0;
    bool wrongFlash_ = false;
    bool guideVisible_ = true;
    bool highContrast_ = false;
};

}  // namespace typing::ui
