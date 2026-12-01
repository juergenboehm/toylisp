#include "navigation_p.h"

namespace multidocument::detail {

bool NavigationTarget::operator==(const NavigationTarget &other) const
{
    return kind == other.kind && objectId == other.objectId && path == other.path
           && fragment == other.fragment;
}

} // namespace multidocument::detail
