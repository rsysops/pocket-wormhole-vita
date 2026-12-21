#include "slick/opengl/ImageData.h"

#include "slick/opengl/PNGImageData.h"

namespace slick::opengl {

int InternalTextureLoader::get2Fold(int fold) {
    int ret = 2;
    while (ret < fold)
        ret *= 2;
    return ret;
}

std::unique_ptr<LoadableImageData> ImageDataFactory::getImageDataFor(const std::string &) {
    return std::make_unique<PNGImageData>();
}

} // namespace slick::opengl
