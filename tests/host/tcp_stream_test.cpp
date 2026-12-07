#include "connection/wifi_connection.h"

#include <gtest/gtest.h>

#include <limits>
#include <memory>

class TcpStreamTest : public ::testing::Test {
protected:
  void SetUp() override {
    fake_tcp::reset();
    fake_tcp::lock_depth = 0;
    fake_timer::now = 0;
    utilities::tcp_fail_queue->errors.clear();
    stream = std::make_unique<utilities::TCPSocketStream>(&pcb);
  }
  void TearDown() override {
    stream.reset();
    EXPECT_EQ(fake_tcp::lock_depth, 0);
  }

  tcp_pcb pcb;
  std::unique_ptr<utilities::TCPSocketStream> stream;
};

TEST_F(TcpStreamTest, ReceivesChainedBuffersAndAcknowledgesReadBytes) {
  ASSERT_NE(pcb.recv, nullptr);
  EXPECT_EQ(pcb.recv(pcb.arg, &pcb, fake_tcp::make_buffer("ab"), ERR_OK), ERR_OK);
  EXPECT_EQ(pcb.recv(pcb.arg, &pcb, fake_tcp::make_buffer("cd"), ERR_OK), ERR_OK);
  EXPECT_EQ(stream->available(), 4);
  EXPECT_EQ(stream->read(), 'a');
  EXPECT_EQ(stream->read(), 'b');
  EXPECT_EQ(stream->read(), 'c');
  EXPECT_EQ(stream->read(), 'd');
  EXPECT_EQ(stream->read(), -1);
  EXPECT_EQ(stream->available(), 0);
  EXPECT_EQ(fake_tcp::received_bytes, 4);
  EXPECT_EQ(fake_tcp::freed_buffers, 2);
}

TEST_F(TcpStreamTest, FreesReceiveBufferOnErrorAndDestruction) {
  pcb.recv(pcb.arg, &pcb, fake_tcp::make_buffer("bad"), ERR_MEM);
  EXPECT_EQ(stream->available(), 0);
  EXPECT_EQ(fake_tcp::freed_buffers, 1);
  pcb.recv(pcb.arg, &pcb, fake_tcp::make_buffer("pending"), ERR_OK);
  stream.reset();
  EXPECT_EQ(fake_tcp::freed_buffers, 2);
  EXPECT_EQ(fake_tcp::close_calls, 1);
  EXPECT_EQ(pcb.arg, nullptr);
  EXPECT_EQ(pcb.recv, nullptr);
  EXPECT_EQ(pcb.error, nullptr);
}

TEST_F(TcpStreamTest, WritesAndReportsWriteFailure) {
  stream->println("speed %d", 12);
  EXPECT_EQ(fake_tcp::written, "speed 12\n");
  EXPECT_EQ(fake_tcp::output_calls, 2);
  fake_tcp::write_result = ERR_MEM;
  EXPECT_EQ(stream->write(static_cast<uint8_t>('x')), static_cast<size_t>(ERR_MEM));
  EXPECT_TRUE(stream->isFailed());
  ASSERT_EQ(utilities::tcp_fail_queue->errors.size(), 1);
  EXPECT_EQ(utilities::tcp_fail_queue->errors[0], ERR_MEM);
  EXPECT_EQ(stream->write(static_cast<uint8_t>('y')), std::numeric_limits<size_t>::max());
  EXPECT_EQ(utilities::tcp_fail_queue->errors.size(), 1);
}

TEST_F(TcpStreamTest, HandlesSynchronousErrorDuringWriteWithoutOutput) {
  fake_tcp::error_during_write = true;
  EXPECT_EQ(stream->write(static_cast<uint8_t>('x')), std::numeric_limits<size_t>::max());
  EXPECT_TRUE(stream->isFailed());
  EXPECT_EQ(fake_tcp::output_calls, 0);
  EXPECT_EQ(utilities::tcp_fail_queue->errors, (std::vector<int>{ERR_MEM, ERR_CLSD}));
  stream.reset();
  EXPECT_EQ(fake_tcp::close_calls, 0);
}

TEST_F(TcpStreamTest, PeerCloseDeregistersCallbacksAndReportsClosed) {
  fake_tcp::close_result = ERR_MEM;
  ASSERT_NE(pcb.recv, nullptr);
  EXPECT_EQ(pcb.recv(pcb.arg, &pcb, nullptr, ERR_OK), ERR_OK);
  EXPECT_TRUE(stream->isFailed());
  EXPECT_EQ(pcb.arg, nullptr);
  EXPECT_EQ(pcb.recv, nullptr);
  EXPECT_EQ(pcb.error, nullptr);
  EXPECT_EQ(fake_tcp::close_calls, 1);
  EXPECT_EQ(fake_tcp::abort_calls, 1);
  EXPECT_EQ(utilities::tcp_fail_queue->errors, (std::vector<int>{ERR_CLSD}));
  stream.reset();
  EXPECT_EQ(fake_tcp::close_calls, 1);
}

TEST_F(TcpStreamTest, AsyncSocketErrorIsReportedWithoutClosingFreedPcb) {
  ASSERT_NE(pcb.error, nullptr);
  pcb.error(pcb.arg, ERR_MEM);
  EXPECT_TRUE(stream->isFailed());
  EXPECT_EQ(utilities::tcp_fail_queue->errors, (std::vector<int>{ERR_MEM}));
  stream.reset();
  EXPECT_EQ(fake_tcp::close_calls, 0);
}

TEST_F(TcpStreamTest, HeartbeatTimesOutOnlyAfterDeadlineAndOnlyOnce) {
  fake_timer::now = 100;
  stream->println("<#>");
  EXPECT_EQ(fake_tcp::written, "<#>\n");
  fake_timer::now = 10000100;
  stream->checkHeartbeatTimeout();
  EXPECT_TRUE(utilities::tcp_fail_queue->errors.empty());
  ++fake_timer::now;
  stream->checkHeartbeatTimeout();
  stream->checkHeartbeatTimeout();
  EXPECT_EQ(utilities::tcp_fail_queue->errors, (std::vector<int>{ERR_TIMEOUT}));
}

TEST_F(TcpStreamTest, ResponseCancelsPendingHeartbeatTimeout) {
  stream->notifyHeartbeatSent();
  pcb.recv(pcb.arg, &pcb, fake_tcp::make_buffer("<response>"), ERR_OK);
  fake_timer::now = 10000001;
  stream->checkHeartbeatTimeout();
  EXPECT_TRUE(utilities::tcp_fail_queue->errors.empty());
}

TEST_F(TcpStreamTest, UnrelatedResponseDoesNotCancelHeartbeatTimeout) {
  stream->notifyHeartbeatSent();
  pcb.recv(pcb.arg, &pcb, fake_tcp::make_buffer("other"), ERR_OK);
  fake_timer::now = 10000001;
  stream->checkHeartbeatTimeout();
  EXPECT_EQ(utilities::tcp_fail_queue->errors, (std::vector<int>{ERR_TIMEOUT}));
}
