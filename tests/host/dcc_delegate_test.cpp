#include "connection/dcc_delegate.h"
#include "ui/lv_msg.h"
#include "definitions.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <vector>

using ::testing::_;
using ::testing::StrictMock;

class EventSink {
public:
  MOCK_METHOD(void, event, (lv_msg_id_t, const void *));
  static void receive(lv_msg_t *msg) {
    static_cast<EventSink *>(lv_msg_get_user_data(msg))->event(msg->id, lv_msg_get_payload(msg));
  }
};

class DelegateTest : public ::testing::Test {
protected:
  void SetUp() override {
    fake_lvgl::result = LV_RESULT_OK;
    fake_lvgl::callback = nullptr;
    fake_lvgl::callback_data = nullptr;
    Loco::registered = nullptr;
  }

  void TearDown() override {
    if (fake_lvgl::callback) {
      run_pending();
    }
    for (auto *sub : subscriptions) {
      lv_msg_unsubscribe(sub);
    }
    Loco::registered = nullptr;
  }

  void subscribe(lv_msg_id_t id) { subscriptions.push_back(lv_msg_subscribe(id, EventSink::receive, &sink)); }
  void run_pending() {
    auto callback = fake_lvgl::callback;
    auto *data = fake_lvgl::callback_data;
    fake_lvgl::callback = nullptr;
    fake_lvgl::callback_data = nullptr;
    ASSERT_NE(callback, nullptr);
    callback(data);
  }

  DCCEXProtocolDelegateImpl delegate;
  StrictMock<EventSink> sink;
  std::vector<lv_msg_sub_dsc_t *> subscriptions;
};

TEST_F(DelegateTest, ListNotificationsAreDeferredAndAddressedToCorrectEvent) {
  struct Case {
    lv_msg_id_t id;
    void (DCCEXProtocolDelegateImpl::*method)();
  };
  const Case cases[] = {
      {MSG_DCC_ROSTER_LIST_RECEIVED, &DCCEXProtocolDelegateImpl::receivedRosterList},
      {MSG_DCC_TURNOUT_LIST_RECEIVED, &DCCEXProtocolDelegateImpl::receivedTurnoutList},
      {MSG_DCC_ROUTE_LIST_RECEIVED, &DCCEXProtocolDelegateImpl::receivedRouteList},
      {MSG_DCC_TURNTABLE_LIST_RECEIVED, &DCCEXProtocolDelegateImpl::receivedTurntableList},
  };
  for (const auto &test : cases) {
    subscribe(test.id);
    (delegate.*test.method)();
    ASSERT_NE(fake_lvgl::callback, nullptr);
    EXPECT_CALL(sink, event(test.id, nullptr));
    run_pending();
  }
}

TEST_F(DelegateTest, TurnoutAndTurntableActionsCarryValuesOnLvglTask) {
  subscribe(MSG_DCC_TURNOUT_CHANGED);
  subscribe(MSG_DCC_TURNTABLE_CHANGED);
  delegate.receivedTurnoutAction(23, true);
  EXPECT_CALL(sink, event(MSG_DCC_TURNOUT_CHANGED, _)).WillOnce([](lv_msg_id_t, const void *payload) {
    ASSERT_NE(payload, nullptr);
    auto *data = static_cast<const TurnoutActionData *>(payload);
    EXPECT_EQ(data->turnoutId, 23);
    EXPECT_TRUE(data->thrown);
  });
  run_pending();
  delegate.receivedTurntableAction(7, 12, false);
  EXPECT_CALL(sink, event(MSG_DCC_TURNTABLE_CHANGED, _)).WillOnce([](lv_msg_id_t, const void *payload) {
    ASSERT_NE(payload, nullptr);
    auto *data = static_cast<const TurntableActionData *>(payload);
    EXPECT_EQ(data->turntableId, 7);
    EXPECT_EQ(data->position, 12);
    EXPECT_FALSE(data->moving);
  });
  run_pending();
}

TEST_F(DelegateTest, BothPowerCallbacksForwardPowerState) {
  subscribe(MSG_DCC_TRACK_POWER_CHANGED);
  delegate.receivedTrackPower(PowerOn);
  EXPECT_CALL(sink, event(MSG_DCC_TRACK_POWER_CHANGED, _)).WillOnce([](lv_msg_id_t, const void *payload) {
    ASSERT_NE(payload, nullptr);
    EXPECT_EQ(*static_cast<const uint8_t *>(payload), PowerOn);
  });
  run_pending();
  delegate.receivedIndividualTrackPower(PowerOff, 65);
  EXPECT_CALL(sink, event(MSG_DCC_TRACK_POWER_CHANGED, _)).WillOnce([](lv_msg_id_t, const void *payload) {
    ASSERT_NE(payload, nullptr);
    EXPECT_EQ(*static_cast<const uint8_t *>(payload), PowerOff);
  });
  run_pending();
}

TEST_F(DelegateTest, LocoUpdateCopiesStateBeforeDeferredDispatch) {
  subscribe(MSG_DCC_LOCO_CHANGED);
  delegate.receivedLocoUpdate(nullptr);
  EXPECT_EQ(fake_lvgl::callback, nullptr);
  Loco loco(42);
  loco.setSpeed(30);
  loco.setDirection(Forward);
  loco.setFunctionStates(5);
  delegate.receivedLocoUpdate(&loco);
  loco.setSpeed(0);
  EXPECT_CALL(sink, event(MSG_DCC_LOCO_CHANGED, _)).WillOnce([](lv_msg_id_t, const void *payload) {
    ASSERT_NE(payload, nullptr);
    auto *data = static_cast<const LocoStatePayload *>(payload);
    EXPECT_EQ(data->address, 42);
    EXPECT_EQ(data->speed, 30);
    EXPECT_EQ(data->direction, Forward);
    EXPECT_EQ(data->functionMap, 5);
  });
  run_pending();
}

TEST_F(DelegateTest, BroadcastUpdatesKnownLocoAndPublishesEvenForUnknownAddress) {
  subscribe(MSG_DCC_LOCO_CHANGED);
  Loco loco(42);
  Loco::registered = &loco;
  delegate.receivedLocoBroadcast(42, 18, Forward, 9);
  EXPECT_EQ(loco.getSpeed(), 18);
  EXPECT_EQ(loco.getDirection(), Forward);
  EXPECT_EQ(loco.getFunctionStates(), 9);
  EXPECT_CALL(sink, event(MSG_DCC_LOCO_CHANGED, _)).WillOnce([](lv_msg_id_t, const void *payload) {
    ASSERT_NE(payload, nullptr);
    auto *data = static_cast<const LocoStatePayload *>(payload);
    EXPECT_EQ(data->address, 42);
    EXPECT_EQ(data->speed, 18);
    EXPECT_EQ(data->direction, Forward);
    EXPECT_EQ(data->functionMap, 9);
  });
  run_pending();
  delegate.receivedLocoBroadcast(77, 3, Reverse, 2);
  EXPECT_EQ(loco.getSpeed(), 18);
  EXPECT_CALL(sink, event(MSG_DCC_LOCO_CHANGED, _)).WillOnce([](lv_msg_id_t, const void *payload) {
    ASSERT_NE(payload, nullptr);
    auto *data = static_cast<const LocoStatePayload *>(payload);
    EXPECT_EQ(data->address, 77);
    EXPECT_EQ(data->speed, 3);
    EXPECT_EQ(data->direction, Reverse);
    EXPECT_EQ(data->functionMap, 2);
  });
  run_pending();
}
