#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/pose_with_covariance_stamped.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "nav2_msgs/action/navigate_to_pose.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "std_msgs/msg/string.hpp"

// Definition der Node-Klasse GoalPose1
class GoalPose1 : public rclcpp::Node
{
public:
    using NavigateToPose = nav2_msgs::action::NavigateToPose;
    using GoalHandleNavigateToPose = rclcpp_action::ClientGoalHandle<NavigateToPose>;

    GoalPose1()
        : Node("goalPose1")
    {
        // Parameter zur Zielposition deklarieren
        this->declare_parameter("goal_pose_x", 20.579);
        this->declare_parameter("goal_pose_y", 1.721);
        this->declare_parameter("goal_pose_z", -0.748);
        this->declare_parameter("goal_pose_w", 0.664);

        // Erzeuge Action-Client für Navigation
        nav_to_pose_client_ = rclcpp_action::create_client<NavigateToPose>(this, "navigate_to_pose");

        // Publisher für das Ergebnis der Navigation
        goal_result_pub_ = this->create_publisher<std_msgs::msg::String>("/nav/goal_result", 10);

        // Starte Timer, um das Ziel nach kurzer Wartezeit zu senden
        timer_ = this->create_wall_timer(
            std::chrono::seconds(2),
            std::bind(&GoalPose1::send_goal, this));
    }

private:
    rclcpp_action::Client<NavigateToPose>::SharedPtr nav_to_pose_client_; // Action-Client
    rclcpp::TimerBase::SharedPtr timer_;                                  // Timer zur einmaligen Ausführung
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr goal_result_pub_; // Publisher für Zielstatus

    // Funktion zum Senden des Navigationsziels
    void send_goal()
    {
        // Warten auf Verfügbarkeit des Action-Servers
        if (!nav_to_pose_client_->wait_for_action_server(std::chrono::seconds(5))) {
            RCLCPP_ERROR(this->get_logger(), "warte auf Navigationsserver");
            return;
        }

        // Lade Zielkoordinaten aus Parametern
        double x = this->get_parameter("goal_pose_x").as_double();
        double y = this->get_parameter("goal_pose_y").as_double();
        double z = this->get_parameter("goal_pose_z").as_double();
        double w = this->get_parameter("goal_pose_w").as_double();

        // Erstelle Zielnachricht
        NavigateToPose::Goal goal_msg;
        goal_msg.pose.header.frame_id = "map";
        goal_msg.pose.header.stamp = this->now();
        goal_msg.pose.pose.position.x = x;
        goal_msg.pose.pose.position.y = y;
        goal_msg.pose.pose.orientation.z = z;
        goal_msg.pose.pose.orientation.w = w;

        RCLCPP_INFO(this->get_logger(), "Ziel gesendet: x=%.2f, y=%.2f, z=%.5f, w=%.5f", x, y, z, w);

        // Optionen zur Handhabung des Ergebnisses definieren
        auto send_goal_options = rclcpp_action::Client<NavigateToPose>::SendGoalOptions();
        send_goal_options.result_callback =
            std::bind(&GoalPose1::result_callback, this, std::placeholders::_1);

        // Sende Ziel asynchron
        nav_to_pose_client_->async_send_goal(goal_msg, send_goal_options);

        // Timer beenden, damit Ziel nur einmal gesendet wird
        timer_->cancel();
    }

    // Callback-Funktion zur Verarbeitung des Navigationsergebnisses
    void result_callback(const GoalHandleNavigateToPose::WrappedResult & result)
    {
        std_msgs::msg::String msg;
        switch (result.code) {
            case rclcpp_action::ResultCode::SUCCEEDED:
                msg.data = "goal_reached";
                RCLCPP_INFO(this->get_logger(), "Ziel erreicht!");
                break;
            case rclcpp_action::ResultCode::ABORTED:
                msg.data = "goal_aborted";
                RCLCPP_WARN(this->get_logger(), "Navigation abgebrochen");
                break;
            case rclcpp_action::ResultCode::CANCELED:
                msg.data = "goal_canceled";
                RCLCPP_WARN(this->get_logger(), "Navigation abgebrochen");
                break;
            default:
                msg.data = "goal_unknown";
                RCLCPP_ERROR(this->get_logger(), "Unbekannter Fehler");
                break;
        }
        // Status über Topic veröffentlichen
        goal_result_pub_->publish(msg);
    }
};

int main(int argc, char ** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<GoalPose1>());
    rclcpp::shutdown();
    return 0;
}

// Startpunkt Robot1
// x: 13.072129249572754
// y: 1.0961761474609375
// z: 0.02813355499411372
// w: 0.9996041732022697

// Endpunkt Robot1
// x: 20.57923126220703
// y: 1.7208309173583984
// z: -0.7480292248606784
// w: 0.6636657884465137
