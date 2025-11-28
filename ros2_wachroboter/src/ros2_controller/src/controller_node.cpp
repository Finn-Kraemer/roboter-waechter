#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/string.hpp>
#include <thread>
#include <cstdlib>
#include <atomic>

// Definition der ControllerNode-Klasse, abgeleitet von rclcpp::Node
class ControllerNode : public rclcpp::Node {
public:
  ControllerNode()
  : Node("controller_node"), ready_for_auth_(false) {

    // Deklaration und Abruf der Parameter guest_id und guard_id
    declare_parameter<int>("guest_id", 29);
    declare_parameter<int>("guard_id", 32);

    domain_id_0_ = get_parameter("guest_id").as_int();
    domain_id_1_ = get_parameter("guard_id").as_int();

    // Ausgabe der geladenen Domain-IDs
    RCLCPP_INFO(get_logger(), "Controller gestartet mit guest_id=%d, guard_id=%d", domain_id_0_, domain_id_1_);

    // Initialisierung des ROS-Kontexts für domain_id_0_
    context_domain0 = std::make_shared<rclcpp::Context>();
    rclcpp::InitOptions options0;
    options0.set_domain_id(domain_id_0_);
    context_domain0->init(0, nullptr, options0);
    node_d0 = std::make_shared<rclcpp::Node>("node_d0", rclcpp::NodeOptions().context(context_domain0));

    // Initialisierung des ROS-Kontexts für domain_id_1_
    context_domain1 = std::make_shared<rclcpp::Context>();
    rclcpp::InitOptions options1;
    options1.set_domain_id(domain_id_1_);
    context_domain1->init(0, nullptr, options1);
    node_d1 = std::make_shared<rclcpp::Node>("node_d1", rclcpp::NodeOptions().context(context_domain1));

    // Definition der QoS-Einstellungen für zuverlässige Kommunikation
    rclcpp::QoS qos(rclcpp::KeepLast(10));
    qos.reliable(); 

    // Abonnement auf das Zielergebnis-Topic in node_d0
    sub_goal_result_d1 = node_d0->create_subscription<std_msgs::msg::String>(
      "/nav/goal_result", qos,
      [this](std_msgs::msg::String::SharedPtr msg) {
        RCLCPP_INFO(this->get_logger(), "Ziel: '%s'", msg->data.c_str());

        // Wenn Ziel erreicht und noch nicht bereit zur Authentifizierung
        if (msg->data == "goal_reached" && !ready_for_auth_) {
          ready_for_auth_ = true;
          RCLCPP_INFO(this->get_logger(), "Ziel erreicht");

          // Starte Guard-Node in domain_id_1 und Guest-Node in domain_id_0
          launch_in_domain(domain_id_1_, "ros2 run wachrobots guard_node");
          std::this_thread::sleep_for(std::chrono::seconds(1));
          launch_in_domain(domain_id_0_, "ros2 run wachrobots guest_node");
        }
      });

    // Publisher zum Senden des Codeworts in node_d1
    pub_codeword_d1 = node_d1->create_publisher<std_msgs::msg::String>("/auth/codeword", 10);

    // Abonnement zum Empfangen des Codeworts in node_d0
    sub_codeword_d0 = node_d0->create_subscription<std_msgs::msg::String>(
      "/auth/codeword", 10,
      [this](std_msgs::msg::String::SharedPtr msg) {
        if (!ready_for_auth_) return;
        RCLCPP_INFO(this->get_logger(), "codeword empfangen");
        pub_codeword_d1->publish(*msg);
      });

    // Publisher für das Authentifizierungsergebnis in node_d0
    pub_result_d0 = node_d0->create_publisher<std_msgs::msg::String>("/auth/result", 10);

    // Abonnement für das Authentifizierungsergebnis in node_d1
    sub_result_d1 = node_d1->create_subscription<std_msgs::msg::String>(
      "/auth/result", 10,
      [this](std_msgs::msg::String::SharedPtr msg) {
        if (!ready_for_auth_) return;

        RCLCPP_INFO(this->get_logger(), "auth/result empfangen");
        pub_result_d0->publish(*msg);

        // Sende je nach Ergebnis die neue Zielpose an den entsprechenden Roboter
        if (msg->data == "GRANTED") {
          RCLCPP_INFO(this->get_logger(), "GRANTED");
          launch_in_domain(domain_id_0_, "ros2 run wachrobots goalPose2");
        } else if (msg->data == "DENIED") {
          RCLCPP_INFO(this->get_logger(), "DENIED");
          launch_in_domain(domain_id_1_, "ros2 run wachrobots goalPose3");
        }
      });

    // Nodes zu den jeweiligen Executoren hinzufügen und Threads starten
    exec0.add_node(node_d0);
    exec1.add_node(node_d1);
    thread0 = std::thread([this]() { exec0.spin(); });
    thread1 = std::thread([this]() { exec1.spin(); });
  }

  // Destruktor: Beende Executoren und warte auf Threads
  ~ControllerNode() {
    exec0.cancel();
    exec1.cancel();
    thread0.join();
    thread1.join();
  }

private:
  // Hilfsfunktion zum Ausführen eines Launch-Kommandos mit spezifischer ROS-Domain-ID
  void launch_in_domain(int domain_id, const std::string &launch_command) {
    std::string command = "bash -c 'ROS_DOMAIN_ID=" + std::to_string(domain_id) + " && " + launch_command + "&'";
    RCLCPP_INFO(this->get_logger(), "Starte: %s", command.c_str());
    system(command.c_str());
  }

  // Membervariablen
  int domain_id_0_, domain_id_1_;
  std::atomic<bool> ready_for_auth_;  // Statusflag für Authentifizierung

  rclcpp::Context::SharedPtr context_domain0, context_domain1;
  std::shared_ptr<rclcpp::Node> node_d0, node_d1;

  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr pub_codeword_d1, pub_result_d0;
  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr sub_codeword_d0, sub_result_d1;

  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr pub_goal_result_d0;
  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr sub_goal_result_d1;

  rclcpp::executors::SingleThreadedExecutor exec0, exec1;
  std::thread thread0, thread1;
};

int main(int argc, char **argv) {
  rclcpp::init(argc, argv);
  auto controller = std::make_shared<ControllerNode>();
  rclcpp::spin(controller);
  rclcpp::shutdown();
  return 0;
}
