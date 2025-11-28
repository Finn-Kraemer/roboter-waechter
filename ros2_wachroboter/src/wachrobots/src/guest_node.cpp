#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include <chrono>
#include <cstdlib>
#include <ctime>

using namespace std::chrono_literals;

// Definition der Node-Klasse GuestNode
class GuestNode : public rclcpp::Node
{
public:
  GuestNode() : Node("guest_node")
  {
    // Abonniere das Ergebnis der Authentifizierung
    result_sub_ = this->create_subscription<std_msgs::msg::String>(
      "/auth/result", 10,
      [this](const std_msgs::msg::String::SharedPtr msg)
      {
        RCLCPP_INFO(this->get_logger(), "Antwort von Guard: %s", msg->data.c_str());

        // Reagiere auf das Ergebnis entsprechend
        if (msg->data == "GRANTED")
        {
          RCLCPP_INFO(this->get_logger(), "Fahre ins Lager (Zielposition 1)...");
        }
        else
        {
          RCLCPP_WARN(this->get_logger(), "Zugang verweigert. Bleibe stehen.");
        }
      });

    // Publisher zum Senden des Codeworts
    codeword_pub_ = this->create_publisher<std_msgs::msg::String>("/auth/codeword", 10);

    // Timer zum verzögerten Senden eines zufälligen Codeworts
    timer_ = this->create_wall_timer(2s, [this]()
    {
      const char* codewords[] = {"husarion", "humble", "rosbot", "foxy"};
      std_msgs::msg::String msg;
      int size = 4;

      // Initialisiere Zufallszahlengenerator
      std::srand(std::time(0));
      int randomIndex = std::rand() % size;

      msg.data = codewords[randomIndex]; // Zufälliges Codewort auswählen

      // Alternative für festes Codewort:
      // msg.data = "humble"; // Zugriff erlaubt
      // msg.data = "foxy";   // Zugriff verweigert

      codeword_pub_->publish(msg);
      RCLCPP_INFO(this->get_logger(), "Codewort '%s' gesendet.", msg.data.c_str());

      // Timer stoppen, um nur einmal zu senden
      timer_->cancel();
    });

    RCLCPP_INFO(this->get_logger(), "GuestNode gestartet.");
  }

private:
  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr codeword_pub_;   // Publisher für Codewort
  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr result_sub_;  // Abonnement für Ergebnis
  rclcpp::TimerBase::SharedPtr timer_;                                 // Timer zum Start der Kommunikation
};

// Einstiegspunkt des Programms
int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<GuestNode>());
  rclcpp::shutdown();
  return 0;
}
