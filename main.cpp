#include <iostream>
#include <cstdlib>
#include <string>
#include <thread>
#include <chrono>
#include "mqtt/async_client.h"

const std::string SERVER_ADDRESS("tcp://broker.emqx.io:1883");
const std::string CLIENT_ID("windows_console_client");
const std::string TOPIC("brubotics/interview");

class callback : public virtual mqtt::callback {
public:
    void connection_lost(const std::string& cause) override {
        std::cout << "\nConnection lost" << std::endl;
        if (!cause.empty())
            std::cout << "\tcause: " << cause << std::endl;
    }

    void delivery_complete(mqtt::delivery_token_ptr token) override {}

    void message_arrived(mqtt::const_message_ptr msg) override {
        std::cout << "Message arrived" << std::endl;
        std::cout << "\ttopic: '" << msg->get_topic() << "'" << std::endl;
        std::cout << "\tpayload: " << "\n" << msg->to_string() << "\n" << std::endl;
    }
};

int main(int argc, char* argv[]) {
    mqtt::async_client client(SERVER_ADDRESS, CLIENT_ID);

    callback cb;
    client.set_callback(cb);

    mqtt::connect_options connOpts;
    connOpts.set_clean_session(true);

    try {
        std::cout << "Connecting to the MQTT server..." << std::flush;
        client.connect(connOpts)->wait();
        std::cout << "OK" << std::endl;

        std::cout << "Subscribing to topic '" << TOPIC << "'..." << std::flush;
        client.start_consuming();
        client.subscribe(TOPIC, 1)->wait();
        std::cout << "OK" << std::endl;

        // Keep the app running to listen for messages
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        // Use Ctrl+C to quit, this is just cleanup logic
        client.disconnect()->wait();
    }
    catch (const mqtt::exception& exc) {
        std::cerr << exc.what() << std::endl;
        return 1;
    }

    return 0;
}