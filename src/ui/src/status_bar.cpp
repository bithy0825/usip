#include "status_bar.hpp"

#include <QLabel>
#include <QTimer>

namespace usip::ui {

status_bar::status_bar(cbuspp::bus<common::executor>& bus, QWidget* parent)
    : ui_protocol(bus, parent)
{
    setup_ui();
    setup_subscriptions();
    setup_connections();
}

status_bar::~status_bar() = default;

void status_bar::setup_ui()
{
    setSizeGripEnabled(false);

    pixel_ = new QLabel(this); // 右下常驻:光标像素取样
    addPermanentWidget(pixel_);

    revert_timer_ = new QTimer(this); // 会话期临时消息的回落倒计时
    revert_timer_->setSingleShot(true);
}

void status_bar::setup_subscriptions()
{
    bus_.on<core::event::pixel_sample_changed>()
        .call(*this, &status_bar::on_pixel_sample_changed);
    bus_.on<core::event::status_message>().call(*this, &status_bar::on_status_message);
    bus_.on<core::event::error_occurred>().call(*this, &status_bar::on_error_occurred);

    // 工具会话提示(左下,含快捷键;申请即显示,驳回路径紧接 canceled 回落)
    bus_.on<core::event::rectangle_draw_requested>().call([this] {
        on_tool_session_started(tr("Rectangle: Drag to draw | Shift: Square | 1-4: "
                                   "Union/Intersect/Difference/Xor | Right-click: Undo | "
                                   "Enter: Apply | Esc: Cancel"));
    });
    bus_.on<core::event::ellipse_draw_requested>().call([this] {
        on_tool_session_started(tr("Ellipse: Drag to draw | Shift: Circle | 1-4: "
                                   "Union/Intersect/Difference/Xor | Right-click: Undo | "
                                   "Enter: Apply | Esc: Cancel"));
    });
    bus_.on<core::event::polygon_draw_requested>().call([this] {
        on_tool_session_started(tr("Polygon: Click to add vertices | Double-click: Close | "
                                   "1-4: Union/Intersect/Difference/Xor | Right-click: Undo | "
                                   "Enter: Apply | Esc: Cancel"));
    });
    bus_.on<core::event::threshold_segment_requested>().call([this] {
        on_tool_session_started(
            tr("Threshold: Drag the range slider or edit Floor/Ceil | Enter: Apply | "
               "Esc: Cancel"));
    });
    bus_.on<core::event::measure_requested>().call([this] {
        on_tool_session_started(
            tr("Measure: Drag from start to end point | Shift: Align H/V | Enter: Apply | "
               "Esc: Cancel"));
    });
    bus_.on<core::event::tool_session_ended>().call(*this, &status_bar::on_tool_session_ended);
}

void status_bar::setup_connections()
{
    // 回落倒计时:临时消息驻留结束 → 回到基线(新消息会重启倒计时,天然抑制竞态)
    connect(revert_timer_, &QTimer::timeout, this, [this] { show_baseline(); });
}

void status_bar::on_pixel_sample_changed(
    const cbuspp::value<std::optional<core::pixel_sample>>& value)
{
    if (!*value) { // 越界/无页:清空
        pixel_->clear();
        return;
    }
    const auto& s = **value;
    const auto gray = [](const std::optional<int>& v) {
        return v ? QString::number(*v) : QStringLiteral("-");
    };
    if (s.secondary) { // 对比模式:同坐标主/副并列
        pixel_->setText(QStringLiteral("X %1   Y %2   S %3   C %4   ")
                .arg(s.pos.x(), 5)
                .arg(s.pos.y(), 5)
                .arg(gray(s.primary), 5)
                .arg(gray(s.secondary), 5));
    } else {
        pixel_->setText(QStringLiteral("X %1   Y %2   Gray %3   ")
                .arg(s.pos.x(), 5)
                .arg(s.pos.y(), 5)
                .arg(gray(s.primary), 5));
    }
}

void status_bar::on_status_message(const cbuspp::value<std::string>& value)
{
    last_info_ = QString::fromStdString(*value); // 反馈成为无会话基线(保持到下一条)
    showMessage(last_info_);
    if (!session_tip_.isEmpty())
        revert_timer_->start(6000); // 会话中:短暂显示后回落会话提示
}

void status_bar::on_error_occurred(const cbuspp::value<common::error&>& value)
{
    last_info_ = QString::fromUtf8((*value).message().data(),
        static_cast<qsizetype>((*value).message().size()));
    showMessage(last_info_);
    if (!session_tip_.isEmpty())
        revert_timer_->start(8000); // 错误多驻留片刻
}

void status_bar::on_tool_session_started(const QString& tip)
{
    session_tip_ = tip;
    revert_timer_->stop();
    showMessage(tip); // 会话提示即基线:常驻至会话结束
}

void status_bar::on_tool_session_ended(const cbuspp::value<core::view_mode>&)
{
    session_tip_.clear();
    revert_timer_->stop();
    show_baseline(); // 回落:最近一条反馈(没有则清屏)
}

void status_bar::show_baseline()
{
    if (!session_tip_.isEmpty())
        showMessage(session_tip_);
    else if (!last_info_.isEmpty())
        showMessage(last_info_);
    else
        clearMessage();
}

}
