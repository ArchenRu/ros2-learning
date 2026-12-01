#include <QApplication>
#include <QLabel>
#include <QMetaObject>
#include <QString>

#include <memory>
#include <sstream>
#include <thread>

#include <rclcpp/rclcpp.hpp>
#include <status_interfaces/msg/system_status.hpp>

using SystemStatus = status_interfaces::msg::SystemStatus;

class SysStatusDisplay : public rclcpp::Node
{
private:
    rclcpp::Subscription<SystemStatus>::SharedPtr subscriber_;
    QLabel *label_;

public:
    SysStatusDisplay() : Node("sys_status_display"), label_(new QLabel())
    {
        subscriber_ = create_subscription<SystemStatus>(
            "sys_status", 10,
            [this](const SystemStatus::SharedPtr msg) {
                const QString text = get_qstr_from_msg(msg);
                QMetaObject::invokeMethod(
                    label_, [label = label_, text]() {
                        label->setText(text);
                        label->adjustSize();
                    },
                    Qt::QueuedConnection);
            });

        label_->setText(get_qstr_from_msg(std::make_shared<SystemStatus>()));
        label_->show();
    }

    ~SysStatusDisplay() override
    {
        delete label_;
    }

    QString get_qstr_from_msg(const SystemStatus::SharedPtr msg)
    {
        std::stringstream show_str;
        show_str << "=========系统状态可视化显示工具==========\n"
                 << "数 据 时 间:\t" << msg->stamp.sec << " s\n"
                 << "主 机 名 称:\t" << msg->host_name << "\n"
                 << "CPU使用率:\t" << msg->cpu_percent << "%\n"
                 << "内存使用率:\t" << msg->memory_percent << "%\n"
                 << "内存总大小:\t" << msg->memory_total << " MB\n"
                 << "剩余有效内存:\t" << msg->memory_available << " MB\n"
                 << "网络发送量:\t" << msg->net_sent << " MB\n"
                 << "网络接收量:\t" << msg->net_recv << " MB\n"
                 << "=======================================";
        return QString::fromStdString(show_str.str());
    }
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    QApplication app(argc, argv);
    auto node = std::make_shared<SysStatusDisplay>();

    rclcpp::on_shutdown([&app]() {
        QMetaObject::invokeMethod(&app, "quit", Qt::QueuedConnection);
    });
    std::thread spin_thread([&node]() {
        rclcpp::spin(node);
    });
    QObject::connect(&app, &QCoreApplication::aboutToQuit, []() {
        rclcpp::shutdown();
    });

    const int exit_code = app.exec();
    if (spin_thread.joinable()) {
        spin_thread.join();
    }
    return exit_code;
}
