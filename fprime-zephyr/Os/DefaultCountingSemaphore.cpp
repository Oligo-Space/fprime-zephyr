// ======================================================================
// \title Os/Zephyr/DefaultCountingSemaphore.cpp
// \brief sets default Os::CountingSemaphore Zephyr implementation via linker
// ======================================================================
#include <new>
#include <type_traits>
#include "Os/CountingSemaphore.hpp"
#include "fprime-zephyr/Os/CountingSemaphore.hpp"

namespace Os {

CountingSemaphoreInterface* CountingSemaphoreInterface::getDelegate(CountingSemaphoreHandleStorage& aligned_new_memory,
                                                                    U32 initial_count) {
    static_assert(std::is_base_of<CountingSemaphoreInterface, Os::Zephyr::Semaphore::ZephyrCountingSemaphore>::value,
                  "Implementation must derive from CountingSemaphoreInterface");
    static_assert(sizeof(Os::Zephyr::Semaphore::ZephyrCountingSemaphore) <= sizeof(CountingSemaphoreHandleStorage),
                  "Handle size not large enough");
    static_assert((FW_HANDLE_ALIGNMENT % alignof(Os::Zephyr::Semaphore::ZephyrCountingSemaphore)) == 0,
                  "Handle alignment invalid");
    auto* ptr = new (aligned_new_memory) Os::Zephyr::Semaphore::ZephyrCountingSemaphore(initial_count);
    FW_ASSERT(ptr != nullptr);
    return ptr;
}

}  // namespace Os
