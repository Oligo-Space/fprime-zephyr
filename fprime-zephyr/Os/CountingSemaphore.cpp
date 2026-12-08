// ======================================================================
// \title Os/Zephyr/CountingSemaphore.cpp
// \brief Zephyr implementation for Os::CountingSemaphore
// ======================================================================
#include <climits>
#include <cstdint>
#include <Fw/Types/Assert.hpp>
#include "fprime-zephyr/Os/CountingSemaphore.hpp"

namespace Os {
namespace Zephyr {
namespace Semaphore {

ZephyrCountingSemaphore::ZephyrCountingSemaphore(U32 initial_count) {
    const int status = k_sem_init(&this->m_handle.m_semaphore, initial_count, UINT_MAX);
    FW_ASSERT(status == 0, static_cast<FwAssertArgType>(status));
}

ZephyrCountingSemaphore::~ZephyrCountingSemaphore() {
    k_sem_reset(&this->m_handle.m_semaphore);
}

CountingSemaphore::Status ZephyrCountingSemaphore::fromTake(int status) {
    if (status == 0) {
        return Status::OP_OK;
    }
    if (status == -EAGAIN || status == -EBUSY) {
        return Status::ERROR_TIMEOUT;
    }
    if (status == -EINVAL) {
        return Status::ERROR_INVALID;
    }
    return Status::ERROR_OTHER;
}

CountingSemaphore::Status ZephyrCountingSemaphore::wait() {
    return this->fromTake(k_sem_take(&this->m_handle.m_semaphore, K_FOREVER));
}

CountingSemaphore::Status ZephyrCountingSemaphore::waitTimeout(const Fw::TimeInterval& interval) {
    const uint64_t milliseconds = (static_cast<uint64_t>(interval.getSeconds()) * 1000ULL) +
                                  (static_cast<uint64_t>(interval.getUSeconds()) / 1000ULL);
    return this->fromTake(k_sem_take(&this->m_handle.m_semaphore, K_MSEC(milliseconds)));
}

CountingSemaphore::Status ZephyrCountingSemaphore::tryWait() {
    return this->fromTake(k_sem_take(&this->m_handle.m_semaphore, K_NO_WAIT));
}

CountingSemaphore::Status ZephyrCountingSemaphore::post() {
    k_sem_give(&this->m_handle.m_semaphore);
    return Status::OP_OK;
}

CountingSemaphoreHandle* ZephyrCountingSemaphore::getHandle() {
    return &this->m_handle;
}

}  // namespace Semaphore
}  // namespace Zephyr
}  // namespace Os
