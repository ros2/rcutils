// Copyright 2026 Open Source Robotics Foundation, Inc.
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

#include <string>

#include "rcutils/allocator.h"
#include "rcutils/env.h"
#include "rcutils/logging.h"
#include "rcutils/types/char_array.h"

// Initialize logging with the given output format, format one message and shut down again.
static std::string format_with(const char * output_format, int severity = RCUTILS_LOG_SEVERITY_INFO)
{
  EXPECT_TRUE(rcutils_set_env("RCUTILS_CONSOLE_OUTPUT_FORMAT", output_format));
  EXPECT_EQ(RCUTILS_RET_OK, rcutils_logging_initialize());
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  rcutils_char_array_t output = rcutils_get_zero_initialized_char_array();
  EXPECT_EQ(RCUTILS_RET_OK, rcutils_char_array_init(&output, 64, &allocator));
  EXPECT_EQ(
    RCUTILS_RET_OK,
    rcutils_logging_format_message(nullptr, severity, "name", 0, "hello", &output));
  std::string result = output.buffer;
  EXPECT_EQ(RCUTILS_RET_OK, rcutils_char_array_fini(&output));
  EXPECT_EQ(RCUTILS_RET_OK, rcutils_logging_shutdown());
  return result;
}

TEST(test_logging_format_string, known_escapes) {
  EXPECT_EQ("a\tb\nhello", format_with("a\\tb\\n{message}"));
  EXPECT_EQ("\x1b[0mhello", format_with("\\x1b[0m{message}"));
}

TEST(test_logging_format_string, unknown_escapes_are_kept) {
  EXPECT_EQ("AB\\qCD hello", format_with("AB\\qCD {message}"));
  EXPECT_EQ("hello \\q", format_with("{message} \\q"));
  EXPECT_EQ("\\qhello\n\\q", format_with("\\q{message}\\n\\q"));
  EXPECT_EQ("hello\\", format_with("{message}\\"));
}

TEST(test_logging_format_string, shorter_format_after_reinitialization) {
  EXPECT_EQ("a long first format hello", format_with("a long first format {message}"));
  EXPECT_EQ("hello", format_with("{message}"));
}

TEST(test_logging_format_string, unknown_severity) {
  EXPECT_EQ("UNKNOWN hello", format_with("{severity} {message}", 5));
  EXPECT_EQ("UNKNOWN hello", format_with("{severity} {message}", -1));
  EXPECT_EQ("UNKNOWN hello", format_with("{severity} {message}", 1000));
}
