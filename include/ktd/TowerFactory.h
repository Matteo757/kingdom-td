#ifndef KTD_TOWERFACTORY_H
#define KTD_TOWERFACTORY_H

#include <memory>
#include "ktd/Path.h"
#include "ktd/Tower.h"
#include "ktd/Vec2.h"

namespace ktd {

std::unique_ptr<Tower> makeTower(TowerType type, const Vec2& position, const Path& path);

}

#endif  // KTD_TOWERFACTORY_H
