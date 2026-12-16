// Copyright 2017 Open Source Robotics Foundation, Inc.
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

#include <limits>
#include <string>

#include "./allocator_testing_utils.h"
#include "./mocking_utils/patch.hpp"
#include "rcutils/allocator.h"
#include "rcutils/strdup.h"

TEST(test_strdup, nominal) {
  {
    std::string typical = "typical";
    auto allocator = rcutils_get_default_allocator();
    char * duped = rcutils_strdup(typical.c_str(), allocator);
    EXPECT_STREQ(typical.c_str(), duped);
    allocator.deallocate(duped, allocator.state);
  }

  {
    std::string empty = "";
    auto allocator = rcutils_get_default_allocator();
    char * duped = rcutils_strdup(empty.c_str(), allocator);
    EXPECT_STREQ(empty.c_str(), duped);
    allocator.deallocate(duped, allocator.state);
  }
}

TEST(test_strdup, various_lengths) {
  auto allocator = rcutils_get_default_allocator();
  for (size_t length = 0; length <= 300; ++length) {
    const std::string str(length, 'a');
    char * duped = rcutils_strdup(str.c_str(), allocator);
    ASSERT_NE(nullptr, duped) << "length " << length;
    EXPECT_STREQ(str.c_str(), duped) << "length " << length;
    allocator.deallocate(duped, allocator.state);
  }
}

// Some memchr() implementations return NULL when the count runs far past the
// end of the string, although the string is null terminated, as one Windows
// runtime does for a count of SIZE_MAX (https://github.com/ros2/rcutils/issues/624).
// Simulate one by making memchr() in rcutils never find the null terminator.
TEST(test_strdup, memchr_misses_null_terminator) {
  auto allocator = rcutils_get_default_allocator();
  const std::string str(300, 'a');
  char * duped = nullptr;
  char * nduped = nullptr;
  {
    auto mock = mocking_utils::make_patch<__COUNTER__, void *(const void *, int, size_t)>(
      "memchr@lib:rcutils",
      [](const void * s, int c, size_t n) -> void * {
        return const_cast<void *>(memchr(s, c, n));
      }).then_call(
      [](const void *, int, size_t) -> void * {
        return nullptr;
      });
    duped = rcutils_strdup(str.c_str(), allocator);
    nduped = rcutils_strndup(str.c_str(), SIZE_MAX, allocator);
  }
  ASSERT_NE(nullptr, duped);
  EXPECT_STREQ(str.c_str(), duped);
  allocator.deallocate(duped, allocator.state);
  // The length would be SIZE_MAX, with no room left for the null terminator.
  EXPECT_EQ(nullptr, nduped);
  allocator.deallocate(nduped, allocator.state);
}

TEST(test_strndup, nominal) {
  {
    std::string typical = "typical";
    auto allocator = rcutils_get_default_allocator();
    char * duped = rcutils_strndup(typical.c_str(), 3, allocator);
    EXPECT_STREQ(typical.substr(0, 3).c_str(), duped);
    allocator.deallocate(duped, allocator.state);
  }

  {
    std::string typical = "typical";
    auto allocator = rcutils_get_default_allocator();
    char * duped = rcutils_strndup(typical.c_str(), 0, allocator);
    size_t expected = 0;
    EXPECT_EQ(expected, strlen(duped));
    EXPECT_STREQ("", duped);
    allocator.deallocate(duped, allocator.state);
  }

  {
    std::string empty = "";
    auto allocator = rcutils_get_default_allocator();
    char * duped = rcutils_strdup(empty.c_str(), allocator);
    EXPECT_STREQ(empty.c_str(), duped);
    allocator.deallocate(duped, allocator.state);
  }
}

TEST(test_strdup, invalid_arguments) {
  auto allocator = rcutils_get_default_allocator();
  auto failing_allocator = get_failing_allocator();
  EXPECT_EQ(NULL, rcutils_strdup(NULL, allocator));
  EXPECT_EQ(NULL, rcutils_strndup(NULL, 5, allocator));
  EXPECT_EQ(NULL, rcutils_strdup("something", failing_allocator));
}

TEST(test_strndup, one_byte_overread) {
  auto allocator = rcutils_get_default_allocator();
  char str[4];
  char * p;
  memcpy(str, "test", sizeof(str));

  // If there is a bug, a one byte overread happens here. Run this test under a
  // memory sanitizer to guarantee it causes a crash.
  p = rcutils_strndup(str, sizeof(str), allocator);
  if (NULL == p) {
    FAIL();
  }
  ASSERT_STREQ(p, "test");
  allocator.deallocate(p, allocator.state);
}

TEST(test_strndup, arbitrary_overread) {
  auto allocator = rcutils_get_default_allocator();
  char str[1];
  char * p;
  memcpy(str, "", sizeof(str));

  // A buggy strndup() doesn't stop copying str at the null byte, instead it
  // copies SIZE_MAX bytes.
  // If there is a bug, this segfaults on anything with a MMU.
  p = rcutils_strndup(str, SIZE_MAX, allocator);
  if (NULL == p) {
    FAIL();
  }
  ASSERT_STREQ(p, str);
  allocator.deallocate(p, allocator.state);
}
