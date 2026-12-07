#pragma once

namespace fake_tcp {
inline int lock_depth = 0;
}

#define LOCK_TCPIP_CORE() (++fake_tcp::lock_depth)
#define UNLOCK_TCPIP_CORE() (--fake_tcp::lock_depth)
