/// Checks shared by the trader samples.
/// After cancel, the sample's own order id must be absent.
#pragma once

#include <string>
#include <vector>

namespace godark_examples {

inline bool order_still_open(const std::vector<std::string>& open_ids, const std::string& own_id) {
    for (const auto& id : open_ids) {
        if (id == own_id) {
            return true;
        }
    }
    return false;
}

}  // namespace godark_examples
