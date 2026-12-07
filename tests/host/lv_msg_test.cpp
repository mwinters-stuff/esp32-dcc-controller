#include "ui/lv_msg.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <atomic>
#include <thread>

using MessageCallback = ::testing::StrictMock<::testing::MockFunction<void(lv_msg_id_t, const void *)>>;

static void mock_callback(lv_msg_t *msg) {
  auto *callback = static_cast<MessageCallback *>(lv_msg_get_user_data(msg));
  callback->Call(msg->id, lv_msg_get_payload(msg));
}

TEST(MessageBus, DispatchesToMatchingSubscribersAndUnsubscribes) {
  MessageCallback first, second, other;
  auto *a = lv_msg_subscribe(10, mock_callback, &first);
  auto *b = lv_msg_subscribe(10, mock_callback, &second);
  auto *c = lv_msg_subscribe(11, mock_callback, &other);
  const int payload = 42;
  EXPECT_CALL(first, Call(10, &payload));
  EXPECT_CALL(second, Call(10, &payload));
  EXPECT_CALL(second, Call(10, nullptr));
  EXPECT_CALL(other, Call(11, &payload));

  lv_msg_send(10, &payload);
  lv_msg_unsubscribe(a);
  lv_msg_send(10, nullptr);
  lv_msg_send(11, &payload);
  lv_msg_unsubscribe(nullptr);
  lv_msg_unsubscribe(b);
  lv_msg_unsubscribe(c);
}

struct Mutation {
  lv_msg_sub_dsc_t *self = nullptr;
  lv_msg_sub_dsc_t *other = nullptr;
  MessageCallback *added = nullptr;
  int calls = 0;
};

static void mutate_subscriptions(lv_msg_t *msg) {
  auto *state = static_cast<Mutation *>(lv_msg_get_user_data(msg));
  ++state->calls;
  lv_msg_unsubscribe(state->self);
  lv_msg_unsubscribe(state->other);
  state->self = lv_msg_subscribe(msg->id, mock_callback, state->added);
}

TEST(MessageBus, DispatchUsesSnapshotWhenSubscriptionsChange) {
  MessageCallback removed, added;
  Mutation state;
  state.added = &added;
  state.self = lv_msg_subscribe(20, mutate_subscriptions, &state);
  state.other = lv_msg_subscribe(20, mock_callback, &removed);

  EXPECT_CALL(removed, Call(20, nullptr));
  lv_msg_send(20, nullptr);
  EXPECT_EQ(state.calls, 1);
  EXPECT_TRUE(::testing::Mock::VerifyAndClearExpectations(&removed));
  EXPECT_CALL(added, Call(20, nullptr));
  lv_msg_send(20, nullptr);
  EXPECT_EQ(state.calls, 1);
  lv_msg_unsubscribe(state.self);
}

static void count_message(lv_msg_t *msg) { ++*static_cast<std::atomic<int> *>(lv_msg_get_user_data(msg)); }

TEST(MessageBus, SupportsConcurrentSubscriptionChanges) {
  std::atomic<int> calls{0};
  auto *stable = lv_msg_subscribe(30, count_message, &calls);
  std::thread modifier([&calls] {
    for (int i = 0; i < 1000; ++i) {
      auto *sub = lv_msg_subscribe(31, count_message, &calls);
      lv_msg_unsubscribe(sub);
    }
  });
  for (int i = 0; i < 1000; ++i) {
    lv_msg_send(30, nullptr);
  }
  modifier.join();
  EXPECT_EQ(calls.load(), 1000);
  lv_msg_unsubscribe(stable);
}

static void set_flag(void *data) { *static_cast<bool *>(data) = true; }

TEST(MessageBus, AsyncWrapperLocksAndReturnsSchedulingResult) {
  bool called = false;
  fake_lvgl::result = LV_RESULT_OK;
  fake_lvgl::called_while_locked = false;
  EXPECT_EQ(lv_async_call_safe(set_flag, &called), LV_RESULT_OK);
  EXPECT_TRUE(fake_lvgl::called_while_locked);
  EXPECT_EQ(fake_lvgl::lock_depth, 0);
  EXPECT_FALSE(called);
  ASSERT_EQ(fake_lvgl::callback, set_flag);
  ASSERT_EQ(fake_lvgl::callback_data, &called);
  fake_lvgl::callback(fake_lvgl::callback_data);
  EXPECT_TRUE(called);
  fake_lvgl::result = LV_RESULT_INVALID;
  fake_lvgl::called_while_locked = false;
  EXPECT_EQ(lv_async_call_safe(set_flag, &called), LV_RESULT_INVALID);
  EXPECT_TRUE(fake_lvgl::called_while_locked);
  EXPECT_EQ(fake_lvgl::lock_depth, 0);
}
