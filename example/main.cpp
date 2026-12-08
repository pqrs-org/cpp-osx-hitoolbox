#include <cerrno>
#include <cstring>
#include <iostream>
#include <memory>
#include <pqrs/osx/autorelease_pool.hpp>
#include <pqrs/osx/hitoolbox.hpp>
#include <pthread.h>
#include <signal.h>

int main() {
  sigset_t signals;
  sigemptyset(&signals);
  sigaddset(&signals, SIGINT);
  // Block SIGINT before starting the dispatcher so its threads inherit the mask.
  if (const auto error = pthread_sigmask(SIG_BLOCK, &signals, nullptr); error != 0) {
    std::cerr << "Failed to block SIGINT: " << std::strerror(error) << std::endl;
    return 1;
  }

  // sigwait needs SIGINT to remain pending if the parent ignored it.
  struct sigaction action{};
  action.sa_handler = SIG_DFL;
  sigemptyset(&action.sa_mask);
  if (sigaction(SIGINT, &action, nullptr) != 0) {
    const auto error = errno;
    std::cerr << "Failed to restore the default SIGINT disposition: " << std::strerror(error) << std::endl;
    return 1;
  }

  auto time_source = std::make_shared<pqrs::dispatcher::hardware_time_source>();
  auto dispatcher = std::make_shared<pqrs::dispatcher::dispatcher>(
      time_source,
      pqrs::osx::autorelease_pool::execute_with_autorelease_pool);

  int exit_status = 0;
  {
    pqrs::osx::hitoolbox::secure_event_input_monitor monitor(dispatcher);
    auto connection = monitor.connect({
        .secure_event_input_enabled_changed = [](bool enabled) {
          std::cout << "secure_event_input_enabled_changed enabled: " << enabled << std::endl;
        },
    });

    monitor.async_start();

    int received_signal;
    if (const auto error = sigwait(&signals, &received_signal); error != 0) {
      std::cerr << "Failed to wait for SIGINT: " << std::strerror(error) << std::endl;
      exit_status = 1;
    }
  }

  dispatcher->terminate();

  if (exit_status == 0) {
    std::cout << "finished" << std::endl;
  }
  return exit_status;
}
