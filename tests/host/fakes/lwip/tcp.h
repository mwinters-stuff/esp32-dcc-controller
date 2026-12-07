#pragma once

#include <cstdint>
#include <cstring>
#include <string>

using err_t = int8_t;
constexpr err_t ERR_OK = 0;
constexpr err_t ERR_CLSD = -15;
constexpr err_t ERR_TIMEOUT = -3;
constexpr err_t ERR_MEM = -1;
constexpr int TCP_WRITE_FLAG_COPY = 1;
constexpr int SOF_KEEPALIVE = 8;

struct pbuf {
  pbuf *next = nullptr;
  void *payload = nullptr;
  uint16_t len = 0;
  uint16_t tot_len = 0;
};

struct tcp_pcb;
using tcp_recv_fn = err_t (*)(void *, tcp_pcb *, pbuf *, err_t);
using tcp_err_fn = void (*)(void *, err_t);

struct tcp_pcb {
  void *arg = nullptr;
  tcp_recv_fn recv = nullptr;
  tcp_err_fn error = nullptr;
  int keep_idle = 0;
  int keep_intvl = 0;
  int keep_cnt = 0;
  int so_options = 0;
};

namespace fake_tcp {
inline err_t write_result = ERR_OK;
inline err_t close_result = ERR_OK;
inline bool error_during_write = false;
inline int output_calls = 0;
inline int close_calls = 0;
inline int abort_calls = 0;
inline int received_bytes = 0;
inline int freed_buffers = 0;
inline std::string written;

inline void reset() {
  write_result = ERR_OK;
  close_result = ERR_OK;
  error_during_write = false;
  output_calls = 0;
  close_calls = 0;
  abort_calls = 0;
  received_bytes = 0;
  freed_buffers = 0;
  written.clear();
}

inline pbuf *make_buffer(const std::string &text) {
  auto *buffer = new pbuf;
  buffer->len = buffer->tot_len = static_cast<uint16_t>(text.size());
  auto *bytes = new uint8_t[text.size()];
  std::memcpy(bytes, text.data(), text.size());
  buffer->payload = bytes;
  return buffer;
}
} // namespace fake_tcp

inline void tcp_arg(tcp_pcb *pcb, void *arg) { pcb->arg = arg; }
inline void tcp_recv(tcp_pcb *pcb, tcp_recv_fn cb) { pcb->recv = cb; }
inline void tcp_err(tcp_pcb *pcb, tcp_err_fn cb) { pcb->error = cb; }
inline void tcp_keepalive(tcp_pcb *) {}
inline err_t tcp_close(tcp_pcb *) {
  ++fake_tcp::close_calls;
  return fake_tcp::close_result;
}
inline void tcp_abort(tcp_pcb *) { ++fake_tcp::abort_calls; }
inline void tcp_recved(tcp_pcb *, int bytes) { fake_tcp::received_bytes += bytes; }
inline err_t tcp_output(tcp_pcb *) {
  ++fake_tcp::output_calls;
  return ERR_OK;
}
inline err_t tcp_write(tcp_pcb *pcb, const uint8_t *buffer, size_t size, int) {
  if (fake_tcp::error_during_write) {
    pcb->error(pcb->arg, ERR_MEM);
  }
  if (fake_tcp::write_result == ERR_OK) {
    fake_tcp::written.append(reinterpret_cast<const char *>(buffer), size);
  }
  return fake_tcp::write_result;
}

inline void pbuf_cat(pbuf *head, pbuf *tail) {
  for (pbuf *node = head; node; node = node->next) {
    node->tot_len += tail->tot_len;
    if (!node->next) {
      node->next = tail;
      break;
    }
  }
}

inline void pbuf_free(pbuf *head) {
  while (head) {
    auto *next = head->next;
    delete[] static_cast<uint8_t *>(head->payload);
    delete head;
    ++fake_tcp::freed_buffers;
    head = next;
  }
}

inline pbuf *pbuf_free_header(pbuf *head, int) {
  if (head->len == 1) {
    auto *next = head->next;
    head->next = nullptr;
    pbuf_free(head);
    return next;
  }
  auto *bytes = static_cast<uint8_t *>(head->payload);
  std::memmove(bytes, bytes + 1, --head->len);
  --head->tot_len;
  return head;
}
