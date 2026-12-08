#ifndef UTILS_HASH_CONFIG_HPP
#define UTILS_HASH_CONFIG_HPP

// STM32 HAL defines HASH_DIGEST_LENGTH() for the on-chip hash peripheral.
// That function-like macro satisfies the ifndef in the CRC32 header, so an
// F Prime array bound then sees a name that does not expand. Drop it before
// selecting the CRC32 implementation. This header is found first because the
// Zephyr library include path precedes F Prime.
#if defined(USE_HAL_DRIVER)
#undef HASH_DIGEST_LENGTH
#endif

#include <Utils/Hash/Crc32/Crc32.hpp>

#endif
