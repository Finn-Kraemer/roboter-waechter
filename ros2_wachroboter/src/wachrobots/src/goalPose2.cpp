#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/pose_with_covariance_stamped.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "nav2_msgs/action/navigate_to_pose.hpp"
#include "rclcpp_action/rclcpp_action.hpp"

// Definition der Node-Klasse GoalPose2
class GoalPose2 : public rclcpp::Node
{
public:
    using NavigateToPose = nav2_msgs::action::NavigateToPose;
    using GoalHandleNavigateToPose = rclcpp_action::ClientGoalHandle<NavigateToPose>;

    GoalPose2()
        : Node("goalPose2")
    {
        // Parameter für Zielkoordinaten deklarieren
        this->declare_parameter("goal_pose_x", 19.602);
        this->declare_parameter("goal_pose_y", -2.118);
        this->declare_parameter("goal_pose_z", -0.948);
        this->declare_parameter("goal_pose_w", 0.318);

        // Action-Client für Navigation erstellen
        nav_to_pose_client_ = rclcpp_action::create_client<NavigateToPose>(this, "navigate_to_pose");

        // Timer starten, um das Ziel mit Verzögerung zu senden
        timer_ = this->create_wall_timer(
            std::chrono::seconds(2),
            std::bind(&GoalPose2::send_goal, this));
    }

private:
    rclcpp_action::Client<NavigateToPose>::SharedPtr nav_to_pose_client_; // Action-Client
    rclcpp::TimerBase::SharedPtr timer_;                                  // Timer zur Verzögerung

    // Funktion zum Senden des Zielpunkts
    void send_goal()
    {
        // Warten auf Verfügbarkeit des Action-Servers
        if (!nav_to_pose_client_->wait_for_action_server(std::chrono::seconds(5))) {
            RCLCPP_ERROR(this->get_logger(), "Navigationsserver nicht erreichbar");
            return;
        }

        // Lade Zielparameter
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

        // Optionen zur Ergebnisbehandlung setzen
        auto send_goal_options = rclcpp_action::Client<NavigateToPose>::SendGoalOptions();
        send_goal_options.result_callback =
            std::bind(&GoalPose2::result_callback, this, std::placeholders::_1);

        // Ziel asynchron senden
        nav_to_pose_client_->async_send_goal(goal_msg, send_goal_options);

        // Timer beenden, um mehrfaches Senden zu verhindern
        timer_->cancel();
    }

    // Callback-Funktion zur Verarbeitung des Navigationsergebnisses
    void result_callback(const GoalHandleNavigateToPose::WrappedResult & result)
    {
        switch (result.code) {
            case rclcpp_action::ResultCode::SUCCEEDED:
                RCLCPP_INFO(this->get_logger(), "Ziel erreicht!");
                break;
            case rclcpp_action::ResultCode::ABORTED:
                RCLCPP_WARN(this->get_logger(), "Navigation abgebrochen");
                break;
            case rclcpp_action::ResultCode::CANCELED:
                RCLCPP_WARN(this->get_logger(), "Navigation abgebrochen");
                break;
            default:
                RCLCPP_ERROR(this->get_logger(), "Unbekannter Fehler");
                break;
        }
    }
};

int main(int argc, char ** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<GoalPose2>());
    rclcpp::shutdown();
    return 0;
}

//point: // Endpunkt Robot1
// x: 20.57923126220703
// y: 1.7208309173583984
// z: -0.7480292248606784
// w: 0.6636657884465137

//point: // EndEndpunkt Robot1
// x: 19.601665496826172
// y: -2.118464469909668
// z: -0.9480452989587335
// w: 0.31813536603503484
