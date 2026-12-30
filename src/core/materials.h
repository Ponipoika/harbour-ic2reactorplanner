#ifndef IC2_MATERIALS_H
#define IC2_MATERIALS_H

#include "types.h"

#include <map>
#include <string>

namespace ic2 {

// Raw/basic material totals for one component (including a heating-cell stack).
std::map<std::string, double> componentMaterialRecipe(const ComponentSpec& spec,
                                                      const VersionProfile& ver,
                                                      int stackSize = 1);

std::string materialDisplayName(const std::string& key);
int materialSortOrder(const std::string& key);

} // namespace ic2

#endif
