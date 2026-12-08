// ======================================================================
// \title Os/Zephyr/CountingSemaphore.hpp
// \brief Zephyr definitions for Os::CountingSemaphore
// ======================================================================
#ifndef OS_ZEPHYR_COUNTING_SEMAPHORE_HPP
#define OS_ZEPHYR_COUNTING_SEMAPHORE_HPP
#include <zephyr/kernel.h>
#include <Os/CountingSemaphore.hpp>

namespace Os {
namespace Zephyr {
namespace Semaphore {

struct ZephyrCountingSemaphoreHandle : public CountingSemaphoreHandle {
    k_sem m_semaphore;
};

class ZephyrCountingSemaphore : public CountingSemaphoreInterface {
  public:
    explicit ZephyrCountingSemaphore(U32 initial_count);

    ~ZephyrCountingSemaphore() override;

    ZephyrCountingSemaphore(const ZephyrCountingSemaphore& other) = delete;

    CountingSemaphoreInterface& operator=(const CountingSemaphoreInterface& other) = delete;

    Status wait() override;

    Status waitTimeout(const Fw::TimeInterval& interval) override;

    Status tryWait() override;

    Status post() override;

    CountingSemaphoreHandle* getHandle() override;

  private:
    Status fromTake(int status);

    ZephyrCountingSemaphoreHandle m_handle;
};

}  // namespace Semaphore
}  // namespace Zephyr
}  // namespace Os
#endif  // OS_ZEPHYR_COUNTING_SEMAPHORE_HPP
