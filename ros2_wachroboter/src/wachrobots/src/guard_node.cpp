#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include <vector>

// Definition der Node-Klasse GuardNode
class GuardNode : public rclcpp::Node
{
public:
  GuardNode() : Node("guard_node")
  {
    using std::placeholders::_1;

    // Abonnement für eingehende Codewörter
    codeword_sub_ = this->create_subscription<std_msgs::msg::String>(
      "/auth/codeword", 10, std::bind(&GuardNode::codeword_callback, this, _1));

    // Publisher für das Authentifizierungsergebnis
    result_pub_ = this->create_publisher<std_msgs::msg::String>("/auth/result", 10);

    // Liste der erlaubten Codewörter definieren
    allowed_codewords_ = {"husarion", "humble"};

    RCLCPP_INFO(this->get_logger(), "GuardNode bereit.");
  }

private:
  // Callback-Funktion, die aufgerufen wird, wenn ein Codewort empfangen wird
  void codeword_callback(const std_msgs::msg::String::SharedPtr msg)
  {
    std::string received = msg->data;
    RCLCPP_INFO(this->get_logger(), "Codewort empfangen: '%s'", received.c_str());

    std_msgs::msg::String result;

    // Prüfen, ob das empfangene Codewort erlaubt ist
    if (std::find(allowed_codewords_.begin(), allowed_codewords_.end(), received) != allowed_codewords_.end())
    {
      result.data = "GRANTED";
      RCLCPP_INFO(this->get_logger(), "Zugang erlaubt. Roboter B darf ins Lager (Zielposition 1).");
    }
    else
    {
      result.data = "DENIED";
      RCLCPP_WARN(this->get_logger(), "Zugang verweigert! Alarm ausgelöst. Fahre zur Polizei (Zielposition 2).");
    }

    // Ergebnis veröffentlichen
    result_pub_->publish(result);
  }

  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr codeword_sub_; // Abonnement auf Codewörter
  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr result_pub_;      // Publisher für Ergebnis
  std::vector<std::string> allowed_codewords_;                          // Liste erlaubter Codewörter
};

int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<GuardNode>());
  rclcpp::shutdown();
  return 0;
}
