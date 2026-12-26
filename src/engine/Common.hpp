#ifndef GAME2D_ENGINE_COMMON_HPP_
#define GAME2D_ENGINE_COMMON_HPP_

namespace game2d {

// Base class for types that own exclusive resources.
class NonCopyable {
protected:
    NonCopyable() = default;
    virtual ~NonCopyable() = default;

public:
    NonCopyable(const NonCopyable&) = delete;
    NonCopyable& operator=(const NonCopyable&) = delete;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_COMMON_HPP_
