#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/pose_with_covariance_stamped.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "nav2_msgs/action/navigate_to_pose.hpp"
#include "rclcpp_action/rclcpp_action.hpp"

// Definition der Node-Klasse GoalPose3
class GoalPose3 : public rclcpp::Node
{
public:
    using NavigateToPose = nav2_msgs::action::NavigateToPose;
    using GoalHandleNavigateToPose = rclcpp_action::ClientGoalHandle<NavigateToPose>;

    GoalPose3()
        : Node("goalPose3")
    {
        // Zielkoordinaten als Parameter deklarieren
        this->declare_parameter("goal_pose_x", 25.645);
        this->declare_parameter("goal_pose_y", 5.942);
        this->declare_parameter("goal_pose_z", 0.624);
        this->declare_parameter("goal_pose_w", 0.782);

        // Erstelle Action-Client für die Navigation
        nav_to_pose_client_ = rclcpp_action::create_client<NavigateToPose>(this, "navigate_to_pose");

        // Timer starten, um Ziel mit kleiner Verzögerung zu senden
        timer_ = this->create_wall_timer(
            std::chrono::seconds(2),
            std::bind(&GoalPose3::send_goal, this));
    }

private:
    rclcpp_action::Client<NavigateToPose>::SharedPtr nav_to_pose_client_; // Client für Navigationsaktion
    rclcpp::TimerBase::SharedPtr timer_;                                  // Timer zur Verzögerung des Sendens

    // Funktion zum Senden des Navigationsziels
    void send_goal()
    {
        // Warten auf Verfügbarkeit des Action-Servers
        if (!nav_to_pose_client_->wait_for_action_server(std::chrono::seconds(5))) {
            RCLCPP_ERROR(this->get_logger(), "Navigationsserver nicht erreichbar");
            return;
        }

        // Parameter abrufen
        double x = this->get_parameter("goal_pose_x").as_double();
        double y = this->get_parameter("goal_pose_y").as_double();
        double z = this->get_parameter("goal_pose_z").as_double();
        double w = this->get_parameter("goal_pose_w").as_double();

        // Zielnachricht vorbereiten
        NavigateToPose::Goal goal_msg;
        goal_msg.pose.header.frame_id = "map";
        goal_msg.pose.header.stamp = this->now();
        goal_msg.pose.pose.position.x = x;
        goal_msg.pose.pose.position.y = y;
        goal_msg.pose.pose.orientation.z = z;
        goal_msg.pose.pose.orientation.w = w;

        RCLCPP_INFO(this->get_logger(), "Ziel gesendet: x=%.2f, y=%.2f, z=%.5f, w=%.5f", x, y, z, w);

        // Optionen für Rückmeldung bei Zielerreichung
        auto send_goal_options = rclcpp_action::Client<NavigateToPose>::SendGoalOptions();
        send_goal_options.result_callback =
            std::bind(&GoalPose3::result_callback, this, std::placeholders::_1);

        // Asynchrones Senden des Ziels
        nav_to_pose_client_->async_send_goal(goal_msg, send_goal_options);

        // Timer beenden, damit nur einmal gesendet wird
        timer_->cancel();
    }

    // Callback-Funktion zur Auswertung des Ergebnisses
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
    rclcpp::spin(std::make_shared<GoalPose3>());
    rclcpp::shutdown();
    return 0;
}

//point: // Startpunkt Robot2
//  x: 21.23790168762207
//  y: 0.3248910903930664
//  z: 0.6811512490440668
//  w: 0.732142729203608

//point: // Endpunkt Robot2
// x: 25.644519805908203
// y: 5.942451477050781
// z: 0.6235630566043378
// w: 0.7817730581429981
