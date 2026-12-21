// Port of app/src/main/java/xyz/znix/xftl/sys/ResourceContext.kt
// (ResourceContext, INativeResource), ported up to the parent's commit in
// UPSTREAM_PORTED.
#pragma once

#include <memory>
#include <vector>

namespace xftl::sys {

class INativeResource {
public:
    virtual ~INativeResource() = default;

    virtual bool freed() const = 0;

    virtual void free() = 0;
};

/**
 * A class to track the allocation of native resources (such as OpenGL
 * textures) and bulk-free them as appropriate.
 *
 * Note that on Linux, the NVIDIA drivers double-free some memory unless you
 * delete *all* your images before exiting (though this seems LWJGL-related),
 * which is annoying for debugging as the process locks up while a coredump
 * is generated.
 *
 * It shares the resources it is given (Kotlin's references), so they stay
 * alive at least until it is destroyed.
 */
class ResourceContext {
public:
    // Kotlin's register(), a keyword in C++. Throws std::invalid_argument if
    // this context is freed, or the resource is.
    void registerResource(std::shared_ptr<INativeResource> resource);

    void freeAll();

private:
    std::vector<std::shared_ptr<INativeResource>> resources_;
    bool freed_ = false;
};

} // namespace xftl::sys
