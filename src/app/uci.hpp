#ifndef STONEWALL_SRC_APP_UCI_HPP_
#define STONEWALL_SRC_APP_UCI_HPP_

#include <iosfwd>

namespace stonewall {

// Read UCI commands until quit or the end of the input. We search on this
// thread, so we only see stop once the search is over.
void RunUci(std::istream& input, std::ostream& output);

}  // namespace stonewall

#endif  // STONEWALL_SRC_APP_UCI_HPP_
