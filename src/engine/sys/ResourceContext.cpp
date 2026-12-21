#include "engine/sys/ResourceContext.h"

#include <stdexcept>

namespace xftl::sys {

void ResourceContext::registerResource(std::shared_ptr<INativeResource> resource) {
    if (freed_)
        throw std::invalid_argument("Cannot register resources to freed context");

    if (resource->freed())
        throw std::invalid_argument("Cannot register already-freed resource");

    resources_.push_back(std::move(resource));
}

void ResourceContext::freeAll() {
    for (const std::shared_ptr<INativeResource> &resource : resources_) {
        // Don't double-free resources
        if (resource->freed())
            continue;

        resource->free();
    }

    freed_ = true;
}

} // namespace xftl::sys
