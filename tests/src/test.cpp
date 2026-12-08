#include <boost/ut.hpp>
#include <chrono>
#include <memory>
#include <pqrs/osx/hitoolbox.hpp>
#include <thread>
#include <utility>

int main() {
  using namespace boost::ut;
  using namespace boost::ut::literals;

  "secure_event_input_monitor_lifetime"_test = [] {
    auto time_source = std::make_shared<pqrs::dispatcher::hardware_time_source>();
    auto dispatcher = std::make_shared<pqrs::dispatcher::dispatcher>(time_source);

    pqrs::signal_slot::scoped_connection connection;
    {
      pqrs::osx::hitoolbox::secure_event_input_monitor monitor(dispatcher,
                                                               std::chrono::milliseconds(1));
      expect(monitor.attached());
      expect(!monitor.connect({}).connected());
      pqrs::osx::hitoolbox::secure_event_input_monitor::handlers handlers{
          .secure_event_input_enabled_changed = [](bool) {},
      };
      auto copied_connection = monitor.connect(handlers);
      expect(copied_connection.connected());
      expect(static_cast<bool>(handlers.secure_event_input_enabled_changed));

      connection = monitor.connect(std::move(handlers));
      expect(connection.connected());
      expect(!handlers.secure_event_input_enabled_changed);
      monitor.async_start();
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
      monitor.async_stop();
    }

    expect(!connection.connected());
    dispatcher->terminate();
  };

  return 0;
}
