// Copyright 2020 Open Source Robotics Foundation, Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <gtest/gtest.h>

#ifndef _WIN32
#include <fcntl.h>
#include <unistd.h>
#endif

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "osrf_testing_tools_cpp/scope_exit.hpp"
#include "rcutils/logging.h"
#include "rcutils/logging_macros.h"
#include "rcutils/types/char_array.h"

#ifdef _WIN32
#define test_setenv(name, value) _putenv_s(name, value)
#define test_unsetenv(name) _putenv_s(name, "")
#else
#define test_setenv(name, value) setenv(name, value, 1)
#define test_unsetenv(name) unsetenv(name)
#endif

static void call_handler(
  const rcutils_log_location_t * location,
  int severity, const char * name, rcutils_time_point_value_t timestamp,
  const char * format, ...)
{
  va_list args;
  va_start(args, format);
  rcutils_logging_console_output_handler(location, severity, name, timestamp, format, &args);
  va_end(args);
}

// There are no outputs of the handler function, and the only result are fprintf() calls.
// This is just a smoke test to check that the code can handle simple inputs cleanly.
TEST(TestLoggingConsoleOutputHandler, typical_inputs) {
  ASSERT_EQ(RCUTILS_RET_OK, rcutils_logging_initialize());
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    EXPECT_EQ(RCUTILS_RET_OK, rcutils_logging_shutdown());
  });

  rcutils_log_location_t log_location = {
    "test_function",
    "test_file",
    1,
  };
  const char * log_name = "test_name";
  rcutils_time_point_value_t timestamp = 1;
  const char * format = "%s - %s";
  call_handler(
    &log_location, RCUTILS_LOG_SEVERITY_DEBUG, log_name, timestamp, format, "part1", "part2");
  call_handler(
    &log_location, RCUTILS_LOG_SEVERITY_INFO, log_name, timestamp, format, "part1", "part2");
  call_handler(
    &log_location, RCUTILS_LOG_SEVERITY_WARN, log_name, timestamp, format, "part1", "part2");
  call_handler(
    &log_location, RCUTILS_LOG_SEVERITY_ERROR, log_name, timestamp, format, "part1", "part2");
  call_handler(
    &log_location, RCUTILS_LOG_SEVERITY_FATAL, log_name, timestamp, format, "part1", "part2");
}

// There are no outputs of the handler function, and the only result are fprintf() calls.
// This is just a smoke test to check that the code can handle bad inputs cleanly.
TEST(TestLoggingConsoleOutputHandler, bad_inputs) {
  rcutils_log_location_t log_location = {
    "test_function",
    "test_file",
    1,
  };
  const char * log_name = "test_name";
  rcutils_time_point_value_t timestamp = 1;
  const char * format = "%s - %s";

  // Check !g_rcutils_logging_initialized
  call_handler(
    &log_location, RCUTILS_LOG_SEVERITY_DEBUG, log_name, timestamp, format, "part1", "part2");

  ASSERT_EQ(RCUTILS_RET_OK, rcutils_logging_initialize());
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    EXPECT_EQ(RCUTILS_RET_OK, rcutils_logging_shutdown());
  });

  call_handler(
    nullptr, RCUTILS_LOG_SEVERITY_INFO, log_name, timestamp, format, "part1", "part2");
  call_handler(
    &log_location, RCUTILS_LOG_SEVERITY_UNSET, log_name, timestamp, format, "part1", "part2");
  call_handler(
    &log_location, RCUTILS_LOG_SEVERITY_INFO, nullptr, timestamp, format, "part1", "part2");
  call_handler(
    &log_location, RCUTILS_LOG_SEVERITY_INFO, log_name, 0, format, "part1", "part2");

  // If format is NULL, this call will segfault on some (but not all) systems
  call_handler(
    &log_location, RCUTILS_LOG_SEVERITY_INFO, log_name, timestamp, "bad format", "part1", "part2");
}

TEST(TestLoggingConsoleOutputHandler, short_file_name_extracts_basename) {
  // Set the output format to use {short_file_name} before initializing
  test_setenv("RCUTILS_CONSOLE_OUTPUT_FORMAT", "{short_file_name}");
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    test_unsetenv("RCUTILS_CONSOLE_OUTPUT_FORMAT");
  });

  ASSERT_EQ(RCUTILS_RET_OK, rcutils_logging_initialize());
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    EXPECT_EQ(RCUTILS_RET_OK, rcutils_logging_shutdown());
  });

  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  rcutils_char_array_t output_buf;
  ASSERT_EQ(RCUTILS_RET_OK, rcutils_char_array_init(&output_buf, 1024, &allocator));
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    EXPECT_EQ(RCUTILS_RET_OK, rcutils_char_array_fini(&output_buf));
  });

  rcutils_log_location_t location = {
    "test_function",
    "/some/long/path/to/my_source_file.cpp",
    42,
  };

  ASSERT_EQ(
    RCUTILS_RET_OK,
    rcutils_logging_format_message(
      &location, RCUTILS_LOG_SEVERITY_INFO, "test_logger", 0,
      "hello", &output_buf));

  std::string output(output_buf.buffer);
  EXPECT_NE(std::string::npos, output.find("my_source_file.cpp"))
    << "Expected basename in output: " << output;
  EXPECT_EQ(std::string::npos, output.find("/some/long/path/to/"))
    << "Full path should not appear in output: " << output;
}

TEST(TestLoggingConsoleOutputHandler, short_file_name_without_path_unchanged) {
  test_setenv("RCUTILS_CONSOLE_OUTPUT_FORMAT", "{short_file_name}");
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    test_unsetenv("RCUTILS_CONSOLE_OUTPUT_FORMAT");
  });

  ASSERT_EQ(RCUTILS_RET_OK, rcutils_logging_initialize());
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    EXPECT_EQ(RCUTILS_RET_OK, rcutils_logging_shutdown());
  });

  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  rcutils_char_array_t output_buf;
  ASSERT_EQ(RCUTILS_RET_OK, rcutils_char_array_init(&output_buf, 1024, &allocator));
  OSRF_TESTING_TOOLS_CPP_SCOPE_EXIT(
  {
    EXPECT_EQ(RCUTILS_RET_OK, rcutils_char_array_fini(&output_buf));
  });

  rcutils_log_location_t location = {
    "test_function",
    "bare_file.cpp",
    10,
  };

  ASSERT_EQ(
    RCUTILS_RET_OK,
    rcutils_logging_format_message(
      &location, RCUTILS_LOG_SEVERITY_INFO, "test_logger", 0,
      "test", &output_buf));

  std::string output(output_buf.buffer);
  EXPECT_NE(std::string::npos, output.find("bare_file.cpp"))
    << "Expected bare filename in output: " << output;
}

#ifndef _WIN32
// The tests below check when the console output handler uses colours.
// On Windows colours are set through the console API, not written to the stream,
// so they can only be observed on the other platforms.
class TestLoggingConsoleColorization : public ::testing::Test
{
protected:
  void SetUp() override
  {
    test_unsetenv("RCUTILS_COLORIZED_OUTPUT");
    test_unsetenv("RCUTILS_LOGGING_USE_STDOUT");
    fflush(stderr);
    saved_stderr_ = dup(STDERR_FILENO);
    ASSERT_NE(-1, saved_stderr_);
  }

  void TearDown() override
  {
    EXPECT_EQ(RCUTILS_RET_OK, rcutils_logging_shutdown());
    fflush(stderr);
    if (-1 != saved_stderr_) {
      dup2(saved_stderr_, STDERR_FILENO);
      close(saved_stderr_);
    }
    for (int fd : opened_fds_) {
      close(fd);
    }
    test_unsetenv("RCUTILS_COLORIZED_OUTPUT");
  }

  // Make stderr a pipe, which is not a terminal.
  void redirect_stderr_to_pipe()
  {
    int fds[2];
    ASSERT_EQ(0, pipe(fds));
    opened_fds_.push_back(fds[0]);
    opened_fds_.push_back(fds[1]);
    redirect_stderr(fds[1], fds[0]);
  }

  // Make stderr a pseudo-terminal.
  // Returns false if the system cannot provide one.
  bool redirect_stderr_to_pty()
  {
    const int primary_fd = posix_openpt(O_RDWR | O_NOCTTY);
    if (-1 == primary_fd) {
      return false;
    }
    opened_fds_.push_back(primary_fd);
    if (0 != grantpt(primary_fd) || 0 != unlockpt(primary_fd)) {
      return false;
    }
    const char * secondary_name = ptsname(primary_fd);
    if (nullptr == secondary_name) {
      return false;
    }
    const int secondary_fd = open(secondary_name, O_RDWR | O_NOCTTY);
    if (-1 == secondary_fd) {
      return false;
    }
    opened_fds_.push_back(secondary_fd);
    if (1 != isatty(secondary_fd)) {
      return false;
    }
    redirect_stderr(secondary_fd, primary_fd);
    return !HasFatalFailure();
  }

  // Return what was written to stderr since it was redirected, or since the last call.
  std::string read_output()
  {
    fflush(stderr);
    std::string output;
    char buffer[256];
    ssize_t count;
    while ((count = read(read_fd_, buffer, sizeof(buffer))) > 0) {
      output.append(buffer, static_cast<size_t>(count));
    }
    return output;
  }

  static bool has_color(const std::string & output)
  {
    return std::string::npos != output.find("\033[");
  }

private:
  void redirect_stderr(int write_fd, int read_fd)
  {
    fflush(stderr);
    ASSERT_NE(-1, dup2(write_fd, STDERR_FILENO));
    // Do not block when reading if nothing was written.
    const int flags = fcntl(read_fd, F_GETFL);
    ASSERT_NE(-1, flags);
    ASSERT_NE(-1, fcntl(read_fd, F_SETFL, flags | O_NONBLOCK));
    read_fd_ = read_fd;
  }

  int saved_stderr_ = -1;
  int read_fd_ = -1;
  std::vector<int> opened_fds_;
};

TEST_F(TestLoggingConsoleColorization, no_color_and_errno_unchanged_if_not_a_tty) {
  ASSERT_NO_FATAL_FAILURE(redirect_stderr_to_pipe());

  // Checking if the stream is a terminal sets errno when it is not one.
  // That must not be visible to the caller, neither from the initialization ...
  errno = 0;
  const rcutils_ret_t ret = rcutils_logging_initialize();
  const int errno_after_initialize = errno;
  ASSERT_EQ(RCUTILS_RET_OK, ret);
  EXPECT_EQ(0, errno_after_initialize);

  // ... nor from logging a message.
  errno = 0;
  rcutils_log(nullptr, RCUTILS_LOG_SEVERITY_ERROR, "name", "message %d", 1);
  const int errno_after_log = errno;
  EXPECT_EQ(0, errno_after_log);

  const std::string output = read_output();
  EXPECT_NE(std::string::npos, output.find("message 1")) << output;
  EXPECT_FALSE(has_color(output)) << output;
}

TEST_F(TestLoggingConsoleColorization, errno_unchanged_if_first_log_call_initializes) {
  ASSERT_NO_FATAL_FAILURE(redirect_stderr_to_pipe());

  // The logging macros initialize the logging system if that was not done yet.
  ASSERT_FALSE(g_rcutils_logging_initialized);
  errno = 0;
  RCUTILS_LOG_ERROR_NAMED("name", "message %d", 1);
  const int errno_after_log = errno;
  ASSERT_TRUE(g_rcutils_logging_initialized);
  EXPECT_EQ(0, errno_after_log);

  const std::string output = read_output();
  EXPECT_NE(std::string::npos, output.find("message 1")) << output;
  EXPECT_FALSE(has_color(output)) << output;
}

TEST_F(TestLoggingConsoleColorization, force_color_if_not_a_tty) {
  ASSERT_NO_FATAL_FAILURE(redirect_stderr_to_pipe());
  test_setenv("RCUTILS_COLORIZED_OUTPUT", "1");
  ASSERT_EQ(RCUTILS_RET_OK, rcutils_logging_initialize());

  rcutils_log(nullptr, RCUTILS_LOG_SEVERITY_ERROR, "name", "message %d", 1);

  const std::string output = read_output();
  EXPECT_NE(std::string::npos, output.find("message 1")) << output;
  EXPECT_TRUE(has_color(output)) << output;
}

TEST_F(TestLoggingConsoleColorization, force_no_color_if_a_tty) {
  if (!redirect_stderr_to_pty()) {
    ASSERT_FALSE(HasFatalFailure());
    GTEST_SKIP() << "could not open a pseudo-terminal";
  }
  test_setenv("RCUTILS_COLORIZED_OUTPUT", "0");
  ASSERT_EQ(RCUTILS_RET_OK, rcutils_logging_initialize());

  rcutils_log(nullptr, RCUTILS_LOG_SEVERITY_ERROR, "name", "message %d", 1);

  const std::string output = read_output();
  EXPECT_NE(std::string::npos, output.find("message 1")) << output;
  EXPECT_FALSE(has_color(output)) << output;
}

TEST_F(TestLoggingConsoleColorization, tty_state_is_decided_at_initialization) {
  ASSERT_NO_FATAL_FAILURE(redirect_stderr_to_pipe());
  ASSERT_EQ(RCUTILS_RET_OK, rcutils_logging_initialize());

  rcutils_log(nullptr, RCUTILS_LOG_SEVERITY_ERROR, "name", "message %d", 1);
  std::string output = read_output();
  EXPECT_NE(std::string::npos, output.find("message 1")) << output;
  EXPECT_FALSE(has_color(output)) << output;

  if (!redirect_stderr_to_pty()) {
    ASSERT_FALSE(HasFatalFailure());
    GTEST_SKIP() << "could not open a pseudo-terminal";
  }

  // The stream is now a terminal, but that is not looked at again ...
  rcutils_log(nullptr, RCUTILS_LOG_SEVERITY_ERROR, "name", "message %d", 2);
  output = read_output();
  EXPECT_NE(std::string::npos, output.find("message 2")) << output;
  EXPECT_FALSE(has_color(output)) << output;

  // ... until logging is initialized again.
  ASSERT_EQ(RCUTILS_RET_OK, rcutils_logging_shutdown());
  ASSERT_EQ(RCUTILS_RET_OK, rcutils_logging_initialize());
  rcutils_log(nullptr, RCUTILS_LOG_SEVERITY_ERROR, "name", "message %d", 3);
  output = read_output();
  EXPECT_NE(std::string::npos, output.find("message 3")) << output;
  EXPECT_TRUE(has_color(output)) << output;
}
#endif  // _WIN32
