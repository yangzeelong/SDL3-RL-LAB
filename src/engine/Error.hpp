#ifndef GAME2D_ENGINE_ERROR_HPP_
#define GAME2D_ENGINE_ERROR_HPP_

namespace game2d {

enum Error {
    SUCCESS = 0,
    FAILED_TO_INIT = 1,
    FAILED_TO_LOAD = 2,
    FAILED_TO_SAVE = 3,
    INVALID_ARGUMENT = 4,
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_ERROR_HPP_
