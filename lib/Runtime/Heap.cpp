#include "veyra/Runtime/Heap.h"
#include "veyra/Runtime/Object.h"

#include <new>      // std::nothrow
#include <cassert>

namespace veyra {
namespace runtime {

/* ========================================================================= */
/* Constructors / Destructor                                                 */
/* ========================================================================= */

Heap::Heap() noexcept
    : Heap(HeapConfig()) {}

Heap::Heap(HeapConfig config) noexcept
    : config_(config),
      stats_(),
      owner_context_(nullptr),
      head_(nullptr),
      threshold_bytes_(config.initial_threshold_bytes) {}

Heap::~Heap() {
    clear();
}

/* ========================================================================= */
/* Config / Stats                                                            */
/* ========================================================================= */

const HeapConfig& Heap::getConfig() const noexcept {
    return config_;
}

void Heap::setConfig(const HeapConfig& config) noexcept {
    config_ = config;
}

const HeapStats& Heap::getStats() const noexcept {
    return stats_;
}

/* ========================================================================= */
/* Context                                                                   */
/* ========================================================================= */

void Heap::setOwnerContext(RuntimeContext* context) noexcept {
    owner_context_ = context;
}

RuntimeContext* Heap::getOwnerContext() const noexcept {
    return owner_context_;
}

/* ========================================================================= */
/* Allocation                                                                */
/* ========================================================================= */

template <typename TObject, typename... TArgs>
TObject* Heap::allocate(TArgs&&... args) {
    TObject* obj = new (std::nothrow) TObject(std::forward<TArgs>(args)...);
    if (!obj) return nullptr;

    obj->addFlag(ObjectFlag::Managed);
    obj->setOwnerContext(owner_context_);

    registerObject(obj);

    if (config_.auto_collect && shouldCollect()) {
        collect();
    }

    return obj;
}

/* ========================================================================= */
/* Registration / Destruction                                                */
/* ========================================================================= */

HeapStatus Heap::registerObject(Object* object) noexcept {
    if (!object) return HeapStatus::InvalidArgument;

    object->setGCNext(head_);
    head_ = object;

    std::size_t size = safeObjectSize(object);

    stats_.object_count++;
    stats_.bytes_allocated += size;

    if (stats_.bytes_allocated > stats_.bytes_peak) {
        stats_.bytes_peak = stats_.bytes_allocated;
    }

    return HeapStatus::Ok;
}

bool Heap::destroyObject(Object* object) noexcept {
    if (!object) return false;

    delete object;
    return true;
}

/* ========================================================================= */
/* Mark Phase                                                                */
/* ========================================================================= */

void Heap::mark(Object* object) noexcept {
    if (!object || object->isMarked()) return;

    object->mark();
    object->clearReferences(); // optional traversal hook
}

void Heap::markAll(const std::vector<Object*>& roots) noexcept {
    for (Object* obj : roots) {
        mark(obj);
    }
}

/* ========================================================================= */
/* GC Sweep                                                                  */
/* ========================================================================= */

std::size_t Heap::collect() noexcept {
    std::size_t reclaimed = 0;

    Object* prev = nullptr;
    Object* current = head_;

    while (current) {
        if (!current->isMarked()) {
            Object* to_delete = current;
            std::size_t size = safeObjectSize(to_delete);

            if (prev) {
                prev->setGCNext(current->getGCNext());
            } else {
                head_ = current->getGCNext();
            }

            current = current->getGCNext();

            delete to_delete;

            stats_.object_count--;
            stats_.bytes_allocated -= size;
            stats_.reclaimed_objects++;
            stats_.reclaimed_bytes += size;

            reclaimed++;
        } else {
            current->unmark();
            prev = current;
            current = current->getGCNext();
        }
    }

    stats_.collections++;
    threshold_bytes_ = computeNextThreshold();

    return reclaimed;
}

/* ========================================================================= */
/* Clear                                                                     */
/* ========================================================================= */

void Heap::clear() noexcept {
    Object* current = head_;

    while (current) {
        Object* next = current->getGCNext();
        delete current;
        current = next;
    }

    head_ = nullptr;
    stats_ = HeapStats();
}

/* ========================================================================= */
/* Queries                                                                   */
/* ========================================================================= */

bool Heap::shouldCollect() const noexcept {
    return stats_.bytes_allocated >= threshold_bytes_;
}

bool Heap::isManaged(Object* object) const noexcept {
    return object && object->isManaged();
}

Object* Heap::head() const noexcept {
    return head_;
}

std::size_t Heap::thresholdBytes() const noexcept {
    return threshold_bytes_;
}

/* ========================================================================= */
/* Internals                                                                 */
/* ========================================================================= */

std::size_t Heap::computeNextThreshold() const noexcept {
    return (stats_.bytes_allocated * config_.growth_factor_percent) / 100;
}

void Heap::unlinkAndDeleteUnmarked() noexcept {
    // (Unused helper reserved for future advanced GC)
}

std::size_t Heap::safeObjectSize(const Object* object) noexcept {
    if (!object) return 0;
    std::size_t size = object->getSizeInBytes();
    return size ? size : sizeof(Object);
}

} /* namespace runtime */
} /* namespace veyra */