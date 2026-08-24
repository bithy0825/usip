#pragma once

#include <QStatusBar>

#include <optional>
#include <string>

#include "event.hpp"
#include "ui_protocol.hpp"

class QLabel;
class QTimer;

namespace usip::ui {

// ─── 状态栏布局约定 ──────────────────────────────────────────────────────────
//   左下(消息区,基线模型:没有新消息就一直保留上一条):
//       基线 = 工具会话提示(会话中)| 最近一条反馈(保存/导出/错误,无会话时);
//       会话中的临时反馈只驻留数秒,随后回落到会话提示;悬停 statusTip 由 Qt
//       原生临时覆盖并自动恢复
//   右下(常驻):光标像素取样 X/Y/灰度(single 仅主页;对比模式主 S/副 C 同坐标)
class status_bar : public ui_protocol<status_bar, QStatusBar> {
    Q_OBJECT
    friend class ui_protocol<status_bar, QStatusBar>;

public:
    explicit status_bar(cbuspp::bus<common::executor>& bus, QWidget* parent = nullptr);
    ~status_bar() override;

    status_bar(const status_bar&) = delete;
    status_bar& operator=(const status_bar&) = delete;
    status_bar(status_bar&&) = delete;
    status_bar& operator=(status_bar&&) = delete;

private:
    void setup_ui();
    void setup_subscriptions();
    void setup_connections();

    // 右下:光标取样(越界/无页 → 清空)
    void on_pixel_sample_changed(
        const cbuspp::value<std::optional<core::pixel_sample>>& value);
    // 左下:反馈/错误 —— 更新最近消息基线;会话中仅临时显示,倒计时后回落提示
    void on_status_message(const cbuspp::value<std::string>& value);
    void on_error_occurred(const cbuspp::value<common::error&>& value);
    // 工具会话提示(任一开启 → 成为基线;canvas 广播结束 → 回落最近反馈)
    void on_tool_session_started(const QString& tip);
    void on_tool_session_ended(const cbuspp::value<core::view_mode>& value);

    // 显示当前基线:会话提示 > 最近反馈 > 清屏
    void show_baseline();

private:
    QLabel* pixel_ { nullptr }; // 右下常驻取样
    QTimer* revert_timer_ { nullptr }; // 会话期临时消息的回落倒计时

    QString session_tip_ { }; // 会话操作提示(空 = 无会话)
    QString last_info_ { }; // 最近一条反馈/错误(无会话时的基线)
};

}
